// Publish a 440 Hz tone into the connection ring, mix one period, and
// write it to the ALSA device. Each period publishes the frames the
// device has consumed onto the master clock. --check reads a captured
// wav and prints the frequency of channel 0. It does not open a device.
#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif

#include "AlsaPeriod.h"
#include "DeviceClock.h"
#include "MixPeriod.h"
#include "WavPcm.h"

#include <math.h>
#include <sched.h>
#include <stdio.h>
#include <string.h>
#include <vector>

namespace {

constexpr uint32_t kRate = 48000;
constexpr uint32_t kAskFrames = 256;
constexpr uint32_t kGain = 65536;
constexpr uint32_t kPage = 4096;
constexpr uint32_t kHeader = 64;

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

void
fill_tone(int16_t* dst, uint32_t frames, uint32_t channels, double* phase,
	double step)
{
	for (uint32_t i = 0; i < frames; i++) {
		int16_t sample = static_cast<int16_t>(sin(*phase) * 16000.0);
		for (uint32_t c = 0; c < channels; c++)
			dst[i * channels + c] = sample;
		*phase += step;
	}
}

uint32_t
ring_slots(uint32_t stride)
{
	uint32_t slot = 4 + stride;
	if (slot <= 4 || kHeader + slot > kPage)
		return 0;
	return (kPage - kHeader) / slot;
}

int
check_wav(const char* path)
{
	uint32_t rate = 0;
	uint32_t channels = 0;
	uint32_t frames = 0;
	status_t error = renku::media::wav_read(path, &rate, &channels, nullptr, 0,
		&frames);
	if (error != B_OK) {
		fprintf(stderr, "wav_read header %s failed: %d\n", path,
			static_cast<int>(error));
		return 1;
	}
	if (channels == 0 || frames == 0) {
		fprintf(stderr, "wav %s has no frames\n", path);
		return 1;
	}
	std::vector<int16_t> samples(static_cast<size_t>(frames) * channels);
	error = renku::media::wav_read(path, &rate, &channels, samples.data(),
		frames, &frames);
	if (error != B_OK) {
		fprintf(stderr, "wav_read %s failed: %d\n", path,
			static_cast<int>(error));
		return 1;
	}

	std::vector<int16_t> left(frames);
	for (uint32_t i = 0; i < frames; i++)
		left[i] = samples[static_cast<size_t>(i) * channels];

	uint32_t begin = 0;
	while (begin < frames && (left[begin] > -200 && left[begin] < 200))
		begin++;
	uint32_t end = frames;
	while (end > begin && (left[end - 1] > -200 && left[end - 1] < 200))
		end--;
	uint32_t count = end - begin;
	if (count < rate / 2) {
		fprintf(stderr, "tone is shorter than half a second (%u frames)\n",
			count);
		return 1;
	}
	double hz = measured_hz(left.data() + begin, count, rate);
	printf("rate %u channels %u frames %u tone %u hz %.3f\n", rate, channels,
		frames, count, hz);
	if (hz < 439.0 || hz > 441.0)
		return 1;
	return 0;
}

struct Play {
	renku::media::AlsaPeriod device;
	renku::media::ConnectionRing ring;
	renku::media::DeviceClock clock;
	bool ringOpen;
};

void
play_init(Play* play)
{
	memset(play, 0, sizeof(*play));
	play->clock.memfd = -1;
	play->ring.memfd = -1;
	play->ring.eventfd = -1;
	play->ring.pidfd = -1;
}

void
play_stop(Play* play)
{
	renku::media::clock_close(&play->clock);
	if (play->ringOpen)
		renku::media::ring_close(&play->ring);
	renku::media::alsa_close(&play->device);
}

int
play_fail(Play* play, const char* what, status_t error)
{
	fprintf(stderr, "%s failed: %d\n", what, static_cast<int>(error));
	play_stop(play);
	return 1;
}

// The device thread asks. EPERM leaves it on SCHED_OTHER. No rlimit change.
void
ask_device_realtime()
{
	sched_param param;
	memset(&param, 0, sizeof(param));
	param.sched_priority = sched_get_priority_min(SCHED_FIFO);
	sched_setscheduler(0, SCHED_FIFO, &param);
}

status_t
publish_position(Play* play, uint32_t* consumed)
{
	status_t error = renku::media::alsa_position(&play->device, consumed);
	if (error != B_OK)
		return error;
	error = renku::media::clock_publish(&play->clock, *consumed,
		play->device.rate);
	if (error == B_BAD_VALUE)
		return B_OK;
	return error;
}

int
play()
{
	Play play;
	play_init(&play);
	status_t error = renku::media::alsa_open(&play.device, "default", kRate, 2,
		kAskFrames);
	if (error != B_OK)
		error = renku::media::alsa_open(&play.device, "default", kRate, 1,
			kAskFrames);
	if (error != B_OK)
		return play_fail(&play, "alsa_open", error);
	printf("device rate %u channels %u period %u\n", play.device.rate,
		play.device.channels, play.device.frames);

	uint32_t stride = play.device.frames * play.device.channels
		* sizeof(int16_t);
	uint32_t slots = ring_slots(stride);
	if (slots < 2) {
		fprintf(stderr, "period %u does not fit a ring slot\n",
			play.device.frames);
		play_stop(&play);
		return 1;
	}

	error = renku::media::ring_create(slots, stride, &play.ring);
	if (error != B_OK)
		return play_fail(&play, "ring_create", error);
	play.ringOpen = true;

	error = renku::media::clock_create(&play.clock);
	if (error != B_OK)
		return play_fail(&play, "clock_create", error);

	const uint32_t periods = play.device.rate * 2 / play.device.frames;
	std::vector<int16_t> slot(static_cast<size_t>(play.device.frames)
		* play.device.channels);
	std::vector<int16_t> period(slot.size());
	renku::media::ConnectionRing* rings[] = { &play.ring };
	uint32_t gains[] = { kGain };
	double phase = 0;
	const double step = 2.0 * 3.14159265358979323846 * 440.0
		/ play.device.rate;
	bool pending = false;
	uint32_t produced = 0;
	uint32_t mixed = 0;
	uint32_t consumed = 0;
	ask_device_realtime();
	while (mixed < periods) {
		if (!pending && produced < periods) {
			fill_tone(slot.data(), play.device.frames, play.device.channels,
				&phase, step);
			pending = true;
		}
		if (pending) {
			error = renku::media::ring_publish(&play.ring, slot.data(),
				slot.size() * sizeof(int16_t));
			if (error == B_OK) {
				pending = false;
				produced++;
				continue;
			}
			if (error != B_WOULD_BLOCK)
				return play_fail(&play, "ring_publish", error);
		}
		error = renku::media::mix_period(rings, gains, 1, period.data(),
			play.device.frames, play.device.channels);
		if (error != B_OK)
			return play_fail(&play, "mix_period", error);
		error = renku::media::alsa_write(&play.device, period.data(),
			play.device.frames);
		if (error != B_OK)
			return play_fail(&play, "alsa_write", error);
		error = publish_position(&play, &consumed);
		if (error != B_OK)
			return play_fail(&play, "clock_publish", error);
		mixed++;
	}

	error = publish_position(&play, &consumed);
	if (error != B_OK)
		return play_fail(&play, "clock_publish", error);
	bigtime_t performance = 0;
	bigtime_t real = 0;
	float drift = 0;
	error = renku::media::clock_read(&play.clock, &performance, &real, &drift);
	uint32_t written = play.device.written;
	play_stop(&play);
	if (error != B_OK) {
		fprintf(stderr, "clock_read failed: %d\n", static_cast<int>(error));
		return 1;
	}
	printf("wrote %u position %u performance %lld\n", written, consumed,
		static_cast<long long>(performance));
	return 0;
}

}  // namespace

int
main(int argc, char** argv)
{
	if (argc == 3 && strcmp(argv[1], "--check") == 0)
		return check_wav(argv[2]);
	if (argc != 1) {
		fprintf(stderr, "usage: media_tone [--check WAV]\n");
		return 2;
	}
	return play();
}
