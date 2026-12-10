#include "../common/CodecMap.h"

#include <MediaFile.h>
#include <MediaFormats.h>
#include <MediaTrack.h>
#include <File.h>

#include <gtest/gtest.h>

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include <string>
#include <vector>

namespace {

void mkdir_p(const std::string& path)
{
	std::string cur;
	for (size_t i = 0; i < path.size(); i++) {
		cur.push_back(path[i]);
		if (path[i] == '/' && cur.size() > 1)
			mkdir(cur.c_str(), 0755);
	}
	mkdir(path.c_str(), 0755);
}

void ensure_plugins()
{
	static bool ready = false;
	if (ready)
		return;
	const char* home = "/tmp/kanso-g27-xdg";
	setenv("XDG_DATA_HOME", home, 1);
	setenv("KANSO_CODEC_HELPERS", KANSO_HELPER_DIR, 1);
	// The opened directory must not itself be a symlink. Path lookup checks
	// the directory with lstat, so a symlink inode never matches the target.
	std::string plugin_dir = KANSO_PLUGIN_DIR;
	std::string media_dir = plugin_dir.substr(0, plugin_dir.rfind('/'));
	std::string addons = std::string(home) + "/kanso/non-packaged/add-ons";
	mkdir_p(addons);
	std::string old_media = addons + "/media";
	unlink((old_media + "/plugins").c_str());
	rmdir(old_media.c_str());
	unlink(old_media.c_str());
	ASSERT_EQ(symlink(media_dir.c_str(), old_media.c_str()), 0);
	ready = true;
}

std::vector<uint8_t> ffmpeg_bytes(const std::string& command)
{
	FILE* pipe = popen(command.c_str(), "r");
	EXPECT_NE(pipe, nullptr);
	std::vector<uint8_t> out;
	if (pipe == NULL)
		return out;
	uint8_t buf[4096];
	size_t n = 0;
	while ((n = fread(buf, 1, sizeof(buf), pipe)) > 0)
		out.insert(out.end(), buf, buf + n);
	int status = pclose(pipe);
	EXPECT_EQ(status, 0) << command;
	return out;
}

uint64_t fnv(const uint8_t* data, size_t size)
{
	uint64_t hash = 14695981039346656037ULL;
	for (size_t i = 0; i < size; i++) {
		hash ^= data[i];
		hash *= 1099511628211ULL;
	}
	return hash;
}

status_t read_all(BMediaTrack* track, std::vector<uint8_t>* out, int64 frame_bytes)
{
	std::vector<uint8_t> chunk(static_cast<size_t>(frame_bytes) * 4096);
	for (;;) {
		int64 count = 4096;
		media_header header;
		status_t status = track->ReadFrames(chunk.data(), &count, &header);
		if (status != B_OK)
			return status;
		if (count <= 0)
			return B_ERROR;
		size_t bytes = static_cast<size_t>(count) * static_cast<size_t>(frame_bytes);
		out->insert(out->end(), chunk.begin(), chunk.begin() + bytes);
	}
}

BMediaTrack* first_track(BMediaFile* file, media_type type)
{
	for (int32 i = 0; i < file->CountTracks(); i++) {
		BMediaTrack* track = file->TrackAt(i);
		if (track == NULL)
			continue;
		media_format encoded;
		if (track->EncodedFormat(&encoded) == B_OK && encoded.type == type)
			return track;
		file->ReleaseTrack(track);
	}
	return NULL;
}

}  // namespace

TEST(CodecPlugin, FormatRoundTrip)
{
	alignas(media_format) unsigned char raw[sizeof(media_format)];
	media_format* format = reinterpret_cast<media_format*>(raw);
	format_set_codec(format, AV_CODEC_ID_VORBIS);
	EXPECT_EQ(format->type, B_MEDIA_ENCODED_AUDIO);
	EXPECT_EQ(format_codec_id(format), AV_CODEC_ID_VORBIS);
	format_set_codec(format, AV_CODEC_ID_H264);
	EXPECT_EQ(format->type, B_MEDIA_ENCODED_VIDEO);
	EXPECT_EQ(format_codec_id(format), AV_CODEC_ID_H264);
	format_set_hint(format, 8);
	EXPECT_EQ(format_hint(format), 8);
}

TEST(CodecPlugin, ListsOggAndWav)
{
	ensure_plugins();
	bool ogg = false;
	bool wav = false;
	media_file_format format;
	int32 cookie = 0;
	while (get_next_file_format(&cookie, &format) == B_OK) {
		if (strcmp(format.short_name, "ogg") == 0)
			ogg = true;
		if (strcmp(format.short_name, "wav") == 0)
			wav = true;
	}
	EXPECT_TRUE(ogg);
	EXPECT_TRUE(wav);
}

TEST(CodecPlugin, WavMatchesFfmpeg)
{
	ensure_plugins();
	BFile file(KANSO_FIXTURE_DIR "/tone.wav", B_READ_ONLY);
	ASSERT_EQ(file.InitCheck(), B_OK);
	BMediaFile media(&file);
	ASSERT_EQ(media.InitCheck(), B_OK);
	BMediaTrack* track = first_track(&media, B_MEDIA_ENCODED_AUDIO);
	ASSERT_NE(track, nullptr);
	media_format decoded;
	decoded.type = B_MEDIA_RAW_AUDIO;
	ASSERT_EQ(track->DecodedFormat(&decoded), B_OK);
	EXPECT_EQ(decoded.u.raw_audio.format, media_raw_audio_format::B_AUDIO_SHORT);
	EXPECT_EQ(static_cast<int>(decoded.u.raw_audio.frame_rate + 0.5f), 48000);
	std::vector<uint8_t> got;
	status_t status = read_all(track, &got, 2);
	EXPECT_EQ(status, B_LAST_BUFFER_ERROR);
	std::vector<uint8_t> want = ffmpeg_bytes(
		"ffmpeg -v error -i '" KANSO_FIXTURE_DIR "/tone.wav' "
		"-map 0:a:0 -f s16le -acodec pcm_s16le -");
	ASSERT_FALSE(want.empty());
	EXPECT_EQ(got.size(), want.size());
	EXPECT_EQ(fnv(got.data(), got.size()), fnv(want.data(), want.size()));
	media.ReleaseTrack(track);
}

TEST(CodecPlugin, VorbisFloatIsClose)
{
	ensure_plugins();
	BFile file(KANSO_FIXTURE_DIR "/tone.ogg", B_READ_ONLY);
	ASSERT_EQ(file.InitCheck(), B_OK);
	BMediaFile media(&file);
	ASSERT_EQ(media.InitCheck(), B_OK);
	BMediaTrack* track = first_track(&media, B_MEDIA_ENCODED_AUDIO);
	ASSERT_NE(track, nullptr);
	media_format decoded;
	ASSERT_EQ(track->DecodedFormat(&decoded), B_OK);
	EXPECT_EQ(decoded.u.raw_audio.format, media_raw_audio_format::B_AUDIO_FLOAT);
	std::vector<uint8_t> got;
	status_t status = read_all(track, &got, 4);
	EXPECT_EQ(status, B_LAST_BUFFER_ERROR);
	std::vector<uint8_t> want = ffmpeg_bytes(
		"ffmpeg -v error -i '" KANSO_FIXTURE_DIR "/tone.ogg' "
		"-map 0:a:0 -f f32le -acodec pcm_f32le -");
	ASSERT_FALSE(want.empty());
	size_t n = got.size() < want.size() ? got.size() : want.size();
	n -= n % 4;
	ASSERT_GT(n, 1000u);
	float max_diff = 0;
	for (size_t i = 0; i + 4 <= n; i += 4) {
		float a = 0;
		float b = 0;
		memcpy(&a, got.data() + i, 4);
		memcpy(&b, want.data() + i, 4);
		float diff = a > b ? a - b : b - a;
		if (diff > max_diff)
			max_diff = diff;
	}
	EXPECT_LT(max_diff, 0.002f);
	media.ReleaseTrack(track);
}

TEST(CodecPlugin, H264StaysYuv)
{
	ensure_plugins();
	BFile file(KANSO_FIXTURE_DIR "/clip.mp4", B_READ_ONLY);
	ASSERT_EQ(file.InitCheck(), B_OK);
	BMediaFile media(&file);
	ASSERT_EQ(media.InitCheck(), B_OK);
	BMediaTrack* track = first_track(&media, B_MEDIA_ENCODED_VIDEO);
	ASSERT_NE(track, nullptr);
	media_format decoded;
	decoded.type = B_MEDIA_RAW_VIDEO;
	ASSERT_EQ(track->DecodedFormat(&decoded), B_OK);
	EXPECT_EQ(decoded.u.raw_video.display.format, B_YUV420);
	int width = decoded.u.raw_video.display.line_width;
	int height = decoded.u.raw_video.display.line_count;
	ASSERT_EQ(width, 160);
	ASSERT_EQ(height, 120);
	int64 frame_bytes = static_cast<int64>(width) * height * 3 / 2;
	std::vector<uint8_t> got;
	status_t status = read_all(track, &got, frame_bytes);
	EXPECT_EQ(status, B_LAST_BUFFER_ERROR);
	std::vector<uint8_t> want = ffmpeg_bytes(
		"ffmpeg -v error -i '" KANSO_FIXTURE_DIR "/clip.mp4' "
		"-map 0:v:0 -f rawvideo -pix_fmt yuv420p -");
	EXPECT_EQ(got.size(), want.size());
	EXPECT_EQ(fnv(got.data(), got.size()), fnv(want.data(), want.size()));
	media.ReleaseTrack(track);
}

TEST(CodecPlugin, H264ScalesWhenAsked)
{
	ensure_plugins();
	BFile file(KANSO_FIXTURE_DIR "/clip.mp4", B_READ_ONLY);
	ASSERT_EQ(file.InitCheck(), B_OK);
	BMediaFile media(&file);
	ASSERT_EQ(media.InitCheck(), B_OK);
	BMediaTrack* track = first_track(&media, B_MEDIA_ENCODED_VIDEO);
	ASSERT_NE(track, nullptr);
	media_format decoded;
	decoded.type = B_MEDIA_RAW_VIDEO;
	decoded.u.raw_video.display.format = B_RGB32;
	ASSERT_EQ(track->DecodedFormat(&decoded), B_OK);
	EXPECT_EQ(decoded.u.raw_video.display.format, B_RGB32);
	int width = decoded.u.raw_video.display.line_width;
	int height = decoded.u.raw_video.display.line_count;
	int64 frame_bytes = static_cast<int64>(width) * height * 4;
	std::vector<uint8_t> got;
	status_t status = read_all(track, &got, frame_bytes);
	EXPECT_EQ(status, B_LAST_BUFFER_ERROR);
	std::vector<uint8_t> want = ffmpeg_bytes(
		"ffmpeg -v error -i '" KANSO_FIXTURE_DIR "/clip.mp4' -map 0:v:0 "
		"-sws_flags bilinear -pix_fmt bgra -f rawvideo -");
	size_t n = got.size() < want.size() ? got.size() : want.size();
	ASSERT_GT(n, 1000u);
	int max_diff = 0;
	for (size_t i = 0; i < n; i++) {
		int diff = got[i] > want[i] ? got[i] - want[i] : want[i] - got[i];
		if (diff > max_diff)
			max_diff = diff;
	}
	EXPECT_LE(max_diff, 8);
	media.ReleaseTrack(track);
}

TEST(CodecPlugin, ResamplesOnlyWhenAsked)
{
	ensure_plugins();
	BFile file(KANSO_FIXTURE_DIR "/tone.wav", B_READ_ONLY);
	ASSERT_EQ(file.InitCheck(), B_OK);
	BMediaFile media(&file);
	ASSERT_EQ(media.InitCheck(), B_OK);
	BMediaTrack* track = first_track(&media, B_MEDIA_ENCODED_AUDIO);
	ASSERT_NE(track, nullptr);
	media_format decoded;
	decoded.type = B_MEDIA_RAW_AUDIO;
	decoded.u.raw_audio.frame_rate = 24000;
	ASSERT_EQ(track->DecodedFormat(&decoded), B_OK);
	EXPECT_EQ(static_cast<int>(decoded.u.raw_audio.frame_rate + 0.5f), 24000);
	std::vector<uint8_t> got;
	status_t status = read_all(track, &got, 2);
	EXPECT_EQ(status, B_LAST_BUFFER_ERROR);
	int64 samples = static_cast<int64>(got.size() / 2);
	EXPECT_GT(samples, 22000);
	EXPECT_LT(samples, 26000);
	media.ReleaseTrack(track);
}

TEST(CodecPlugin, EncodesWavToneToOgg)
{
	ensure_plugins();
	const int rate = 48000;
	const int frames = rate;
	std::vector<int16_t> tone(frames);
	double phase = 0;
	for (int i = 0; i < frames; i++) {
		tone[i] = static_cast<int16_t>(16000 * sin(phase));
		phase += 2 * 3.141592653589793 * 440.0 / rate;
	}

	media_file_format ogg;
	memset(&ogg, 0, sizeof(ogg));
	bool found = false;
	int32 cookie = 0;
	media_file_format format;
	while (get_next_file_format(&cookie, &format) == B_OK) {
		if (strcmp(format.short_name, "ogg") == 0) {
			ogg = format;
			found = true;
			break;
		}
	}
	ASSERT_TRUE(found);

	const char* path = "/tmp/kanso-g27-tone.ogg";
	BFile out(path, B_WRITE_ONLY | B_CREATE_FILE | B_ERASE_FILE);
	ASSERT_EQ(out.InitCheck(), B_OK);
	BMediaFile dest(&out, &ogg);
	ASSERT_EQ(dest.InitCheck(), B_OK);
	media_format raw;
	raw.type = B_MEDIA_RAW_AUDIO;
	raw.u.raw_audio.frame_rate = rate;
	raw.u.raw_audio.channel_count = 1;
	raw.u.raw_audio.format = media_raw_audio_format::B_AUDIO_SHORT;
	raw.u.raw_audio.byte_order = B_MEDIA_LITTLE_ENDIAN;
	media_format encoded;
	media_codec_info codec;
	int32 encoder_cookie = 0;
	ASSERT_EQ(get_next_encoder(&encoder_cookie, &ogg, &raw, &encoded, &codec),
		B_OK);
	EXPECT_EQ(codec.sub_id, AV_CODEC_ID_VORBIS);
	BMediaTrack* track = dest.CreateTrack(&raw, &codec);
	ASSERT_NE(track, nullptr);
	ASSERT_EQ(track->InitCheck(), B_OK);
	ASSERT_EQ(dest.CommitHeader(), B_OK);
	int64 at = 0;
	while (at < frames) {
		int64 count = 1024;
		if (at + count > frames)
			count = frames - at;
		ASSERT_EQ(track->WriteFrames(tone.data() + at, count), B_OK);
		at += count;
	}
	int64 none = 0;
	media_encode_info flush;
	ASSERT_EQ(track->WriteFrames(NULL, none, &flush), B_OK);
	ASSERT_EQ(dest.CloseFile(), B_OK);
	dest.ReleaseTrack(track);

	BFile in(path, B_READ_ONLY);
	BMediaFile again(&in);
	ASSERT_EQ(again.InitCheck(), B_OK);
	BMediaTrack* back = first_track(&again, B_MEDIA_ENCODED_AUDIO);
	ASSERT_NE(back, nullptr);
	media_format decoded;
	decoded.type = B_MEDIA_RAW_AUDIO;
	decoded.u.raw_audio.format = media_raw_audio_format::B_AUDIO_SHORT;
	ASSERT_EQ(back->DecodedFormat(&decoded), B_OK);
	EXPECT_EQ(decoded.u.raw_audio.channel_count, 1u);
	EXPECT_EQ(static_cast<int>(decoded.u.raw_audio.frame_rate + 0.5f), rate);
	std::vector<uint8_t> pcm;
	EXPECT_EQ(read_all(back, &pcm, 2), B_LAST_BUFFER_ERROR);
	int samples = static_cast<int>(pcm.size() / 2);
	EXPECT_GT(samples, 40000);
	EXPECT_LT(samples, 56000);
	const int16_t* data = reinterpret_cast<const int16_t*>(pcm.data());
	int peak = 0;
	int crossings = 0;
	for (int i = 0; i < samples; i++) {
		int mag = data[i] < 0 ? -data[i] : data[i];
		if (mag > peak)
			peak = mag;
		if (i > 0 && ((data[i - 1] < 0 && data[i] >= 0)
			|| (data[i - 1] >= 0 && data[i] < 0))) {
			crossings++;
		}
	}
	EXPECT_GT(peak, 1000);
	double hz = crossings * static_cast<double>(rate) / (2.0 * samples);
	EXPECT_NEAR(hz, 440.0, 15.0);
	again.ReleaseTrack(back);
	unlink(path);
}

void write_be32(FILE* file, uint32 value)
{
	uint8_t bytes[4] = {
		static_cast<uint8_t>(value >> 24),
		static_cast<uint8_t>(value >> 16),
		static_cast<uint8_t>(value >> 8),
		static_cast<uint8_t>(value)
	};
	fwrite(bytes, 1, 4, file);
}

TEST(CodecPlugin, AuPcmRoundTrip)
{
	ensure_plugins();
	const int rate = 48000;
	const int frames = 4800;
	std::vector<int16_t> tone(frames);
	for (int i = 0; i < frames; i++)
		tone[i] = static_cast<int16_t>(1000 + (i % 50));

	const char* path = "/tmp/kanso-g27-tone.au";
	FILE* file = fopen(path, "wb");
	ASSERT_NE(file, nullptr);
	write_be32(file, 0x2e736e64);
	write_be32(file, 24);
	write_be32(file, (uint32)frames * 2);
	write_be32(file, 3);
	write_be32(file, rate);
	write_be32(file, 1);
	for (int i = 0; i < frames; i++) {
		uint16_t sample = (uint16_t)tone[i];
		uint8_t bytes[2] = {
			static_cast<uint8_t>(sample >> 8),
			static_cast<uint8_t>(sample)
		};
		fwrite(bytes, 1, 2, file);
	}
	ASSERT_EQ(fclose(file), 0);

	BFile input(path, B_READ_ONLY);
	ASSERT_EQ(input.InitCheck(), B_OK);
	BMediaFile media(&input);
	ASSERT_EQ(media.InitCheck(), B_OK);
	media_file_format info;
	ASSERT_EQ(media.GetFileFormatInfo(&info), B_OK);
	EXPECT_STREQ(info.short_name, "au");
	BMediaTrack* track = first_track(&media, B_MEDIA_RAW_AUDIO);
	ASSERT_NE(track, nullptr);
	media_format decoded;
	decoded.type = B_MEDIA_RAW_AUDIO;
	ASSERT_EQ(track->DecodedFormat(&decoded), B_OK);
	EXPECT_EQ(decoded.u.raw_audio.format, media_raw_audio_format::B_AUDIO_SHORT);
	EXPECT_EQ(decoded.u.raw_audio.byte_order, (uint32)B_MEDIA_LITTLE_ENDIAN);
	EXPECT_EQ(static_cast<int>(decoded.u.raw_audio.frame_rate + 0.5f), rate);
	std::vector<uint8_t> got;
	EXPECT_EQ(read_all(track, &got, 2), B_LAST_BUFFER_ERROR);
	ASSERT_EQ(got.size(), tone.size() * 2);
	EXPECT_EQ(memcmp(got.data(), tone.data(), got.size()), 0);
	media.ReleaseTrack(track);
	unlink(path);
}
