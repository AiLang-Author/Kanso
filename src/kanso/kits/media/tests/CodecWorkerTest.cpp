#include "ConnectionRing.h"
#include "WavPcm.h"

#include <math.h>
#include <signal.h>
#include <spawn.h>
#include <stdio.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>
#include <vector>

#include <gtest/gtest.h>

extern char** environ;

namespace {

double
measured_hz(const int16_t* samples, uint32_t count, uint32_t rate)
{
	int sign = 0;
	int crossings = 0;
	for (uint32_t i = 0; i < count; i++) {
		int s = samples[i] > 0 ? 1 : samples[i] < 0 ? -1 : 0;
		if (s == 0)
			continue;
		if (sign != 0 && s != sign)
			crossings++;
		sign = s;
	}
	return static_cast<double>(crossings) * rate / (2.0 * count);
}

struct Child {
	pid_t pid;
	Child() : pid(-1) {}
	~Child()
	{
		if (pid > 0) {
			kill(pid, SIGKILL);
			waitpid(pid, nullptr, 0);
		}
	}
};

}  // namespace

TEST(MediaCodec, ResampledFileIs440)
{
	constexpr uint32_t kSourceRate = 44100;
	constexpr uint32_t kDeviceRate = 48000;
	constexpr uint32_t kChannels = 2;
	constexpr uint32_t kFrames = 256;
	constexpr uint32_t kStride = kFrames * kChannels * sizeof(int16_t);
	constexpr uint32_t kSlots = 3;

	char path[64];
	snprintf(path, sizeof(path), "/tmp/kanso-media-codec-%d.wav",
		static_cast<int>(getpid()));
	kanso::media::WavPcm wav;
	wav.fd = -1;
	struct CloseWav {
		kanso::media::WavPcm* wav;
		const char* path;
		~CloseWav()
		{
			if (wav->fd >= 0)
				kanso::media::wav_close(wav);
			unlink(path);
		}
	} closeWav{ &wav, path };

	ASSERT_EQ(kanso::media::wav_create(&wav, path, kSourceRate, kChannels),
		B_OK);
	const uint32_t sourceFrames = kSourceRate;
	std::vector<int16_t> tone(static_cast<size_t>(sourceFrames) * kChannels);
	double phase = 0;
	const double step = 2.0 * M_PI * 440.0 / kSourceRate;
	for (uint32_t i = 0; i < sourceFrames; i++) {
		int16_t sample = static_cast<int16_t>(sin(phase) * 16000.0);
		tone[static_cast<size_t>(i) * kChannels] = sample;
		tone[static_cast<size_t>(i) * kChannels + 1] = sample;
		phase += step;
	}
	ASSERT_EQ(kanso::media::wav_write(&wav, tone.data(), sourceFrames), B_OK);
	ASSERT_EQ(kanso::media::wav_close(&wav), B_OK);

	kanso::media::ConnectionRing ring;
	ASSERT_EQ(kanso::media::ring_create(kSlots, kStride, &ring), B_OK);
	struct CloseRing {
		kanso::media::ConnectionRing* ring;
		~CloseRing() { kanso::media::ring_close(ring); }
	} closeRing{ &ring };

	char memfd[16];
	char eventfd[16];
	char rate[16];
	char channels[16];
	char frames[16];
	snprintf(memfd, sizeof(memfd), "%d", 3);
	snprintf(eventfd, sizeof(eventfd), "%d", 4);
	snprintf(rate, sizeof(rate), "%u", kDeviceRate);
	snprintf(channels, sizeof(channels), "%u", kChannels);
	snprintf(frames, sizeof(frames), "%u", kFrames);
	char* args[] = {
		const_cast<char*>(MEDIA_CODEC_PATH),
		memfd, eventfd, rate, channels, frames, path, nullptr
	};

	posix_spawn_file_actions_t actions;
	ASSERT_EQ(posix_spawn_file_actions_init(&actions), 0);
	ASSERT_EQ(posix_spawn_file_actions_adddup2(&actions, ring.memfd, 3), 0);
	ASSERT_EQ(posix_spawn_file_actions_adddup2(&actions, ring.eventfd, 4), 0);
	Child child;
	int spawned = posix_spawn(&child.pid, MEDIA_CODEC_PATH, &actions, nullptr,
		args, environ);
	posix_spawn_file_actions_destroy(&actions);
	ASSERT_EQ(spawned, 0);
	ASSERT_EQ(kanso::media::ring_watch_peer(&ring, child.pid), B_OK);

	std::vector<int16_t> captured;
	int16_t period[kFrames * kChannels];
	for (;;) {
		size_t size = 0;
		status_t error = kanso::media::ring_consume(&ring, period, sizeof(period),
			&size, 5000000);
		if (error == B_CANCELED)
			break;
		ASSERT_EQ(error, B_OK);
		ASSERT_EQ(size, sizeof(period));
		for (uint32_t i = 0; i < kFrames; i++)
			captured.push_back(period[i * kChannels]);
	}

	int status = 0;
	ASSERT_EQ(waitpid(child.pid, &status, 0), child.pid);
	child.pid = -1;
	ASSERT_TRUE(WIFEXITED(status));
	ASSERT_EQ(WEXITSTATUS(status), 0);

	ASSERT_GT(captured.size(), static_cast<size_t>(kDeviceRate / 2));
	uint32_t begin = 0;
	while (begin < captured.size()
		&& captured[begin] > -200 && captured[begin] < 200)
		begin++;
	uint32_t end = static_cast<uint32_t>(captured.size());
	while (end > begin && captured[end - 1] > -200 && captured[end - 1] < 200)
		end--;
	uint32_t count = end - begin;
	ASSERT_GT(count, kDeviceRate / 2);
	double hz = measured_hz(captured.data() + begin, count, kDeviceRate);
	EXPECT_GE(hz, 439.0);
	EXPECT_LE(hz, 441.0);
}
