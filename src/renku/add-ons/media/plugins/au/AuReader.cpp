#include <ReaderPlugin.h>

#include <DataIO.h>

#include <new>
#include <stdio.h>
#include <string.h>

#include <vector>

namespace {

const uint32 kSndMagic = 0x2e736e64;
const int kChunkFrames = 1024;

enum {
	kMulaw = 1,
	kLinear8 = 2,
	kLinear16 = 3,
	kLinear32 = 5,
	kFloat = 6,
	kAlaw = 27
};

uint32 read_be32(const uint8_t* bytes)
{
	return (uint32)bytes[0] << 24 | (uint32)bytes[1] << 16
		| (uint32)bytes[2] << 8 | (uint32)bytes[3];
}

int16_t expand_mulaw(uint8_t value)
{
	value = static_cast<uint8_t>(~value);
	int sign = value & 0x80;
	int exponent = (value >> 4) & 0x07;
	int mantissa = value & 0x0f;
	int sample = ((mantissa << 3) + 0x84) << exponent;
	sample -= 0x84;
	if (sign != 0)
		sample = -sample;
	if (sample > 32767)
		sample = 32767;
	if (sample < -32768)
		sample = -32768;
	return static_cast<int16_t>(sample);
}

int16_t expand_alaw(uint8_t value)
{
	value ^= 0x55;
	int sign = value & 0x80;
	int exponent = (value >> 4) & 0x07;
	int mantissa = value & 0x0f;
	int sample = mantissa << 4;
	if (exponent > 0)
		sample = (sample + 0x108) << (exponent - 1);
	else
		sample += 8;
	if (sign == 0)
		sample = -sample;
	return static_cast<int16_t>(sample);
}

class AuReader : public Reader {
public:
	AuReader()
		:
		io(NULL),
		data_start(0),
		frame_count(0),
		rate(0),
		channels(0),
		stored_bytes(0),
		frame_bytes(0),
		sample_format(0),
		byte_order(0),
		compand(0)
	{
	}

	virtual const char* Copyright()
	{
		return "Renku Sun audio reader";
	}

	virtual status_t Sniff(int32* streamCount)
	{
		io = dynamic_cast<BPositionIO*>(Source());
		if (io == NULL)
			return B_BAD_VALUE;
		uint8_t header[24];
		if (io->ReadAt(0, header, sizeof(header)) != (ssize_t)sizeof(header))
			return B_ERROR;
		if (read_be32(header) != kSndMagic)
			return B_ERROR;

		data_start = read_be32(header + 4);
		uint32 data_size = read_be32(header + 8);
		uint32 format = read_be32(header + 12);
		rate = read_be32(header + 16);
		channels = read_be32(header + 20);
		if (rate == 0 || channels == 0 || data_start < sizeof(header))
			return B_ERROR;

		off_t file_end = io->Seek(0, SEEK_END);
		io->Seek(0, SEEK_SET);
		if (file_end < (off_t)data_start)
			return B_ERROR;
		off_t available = file_end - (off_t)data_start;
		if (data_size == 0xffffffff || (off_t)data_size > available)
			data_size = (uint32)available;

		compand = 0;
		byte_order = B_MEDIA_BIG_ENDIAN;
		switch (format) {
			case kLinear8:
				sample_format = media_raw_audio_format::B_AUDIO_UCHAR;
				stored_bytes = 1;
				break;
			case kLinear16:
				sample_format = media_raw_audio_format::B_AUDIO_SHORT;
				stored_bytes = 2;
				break;
			case kLinear32:
				sample_format = media_raw_audio_format::B_AUDIO_INT;
				stored_bytes = 4;
				break;
			case kFloat:
				sample_format = media_raw_audio_format::B_AUDIO_FLOAT;
				stored_bytes = 4;
				break;
			case kMulaw:
			case kAlaw:
				sample_format = media_raw_audio_format::B_AUDIO_SHORT;
				stored_bytes = 1;
				compand = format;
				byte_order = B_MEDIA_LITTLE_ENDIAN;
				break;
			default:
				return B_ERROR;
		}

		if (data_size < channels * stored_bytes)
			return B_ERROR;
		frame_count = data_size / (channels * stored_bytes);
		frame_bytes = compand != 0 ? channels * 2 : channels * stored_bytes;
		stored.resize((size_t)kChunkFrames * channels * stored_bytes);
		pcm.resize((size_t)kChunkFrames * frame_bytes);
		*streamCount = 1;
		return B_OK;
	}

	virtual void GetFileFormatInfo(media_file_format* info)
	{
		memset(info, 0, sizeof(*info));
		info->capabilities = media_file_format::B_READABLE
			| media_file_format::B_KNOWS_RAW_AUDIO
			| media_file_format::B_PERFECTLY_SEEKABLE;
		info->family = B_MISC_FORMAT_FAMILY;
		info->version = 100;
		snprintf(info->short_name, sizeof(info->short_name), "au");
		snprintf(info->pretty_name, sizeof(info->pretty_name), "Sun audio");
		snprintf(info->mime_type, sizeof(info->mime_type), "audio/x-au");
		snprintf(info->file_extension, sizeof(info->file_extension), "au");
	}

	virtual status_t AllocateCookie(int32 streamNumber, void** cookie)
	{
		if (streamNumber != 0)
			return B_BAD_INDEX;
		int64* position = new(std::nothrow) int64(0);
		if (position == NULL)
			return B_NO_MEMORY;
		*cookie = position;
		return B_OK;
	}

	virtual status_t FreeCookie(void* cookie)
	{
		delete static_cast<int64*>(cookie);
		return B_OK;
	}

	virtual status_t GetStreamInfo(void* cookie, int64* frames,
		bigtime_t* duration, media_format* format, const void** infoBuffer,
		size_t* infoSize)
	{
		(void)cookie;
		*frames = frame_count;
		*duration = rate == 0 ? 0 : frame_count * 1000000LL / rate;
		format->type = B_MEDIA_RAW_AUDIO;
		memset(&format->u.raw_audio, 0, sizeof(format->u.raw_audio));
		format->u.raw_audio.frame_rate = (float)rate;
		format->u.raw_audio.channel_count = channels;
		format->u.raw_audio.format = sample_format;
		format->u.raw_audio.byte_order = byte_order;
		format->u.raw_audio.buffer_size = (size_t)kChunkFrames * frame_bytes;
		*infoBuffer = NULL;
		*infoSize = 0;
		return B_OK;
	}

	virtual status_t Seek(void* cookie, uint32 flags, int64* frame,
		bigtime_t* time)
	{
		int64* position = static_cast<int64*>(cookie);
		if ((flags & B_MEDIA_SEEK_TO_FRAME) != 0) {
			if (*frame < 0)
				*frame = 0;
			if (*frame > frame_count)
				*frame = frame_count;
			*position = *frame;
			*time = rate == 0 ? 0 : *position * 1000000LL / rate;
			return B_OK;
		}
		if ((flags & B_MEDIA_SEEK_TO_TIME) != 0) {
			int64 at = rate == 0 ? 0 : *time * rate / 1000000LL;
			if (at < 0)
				at = 0;
			if (at > frame_count)
				at = frame_count;
			*position = at;
			*frame = at;
			return B_OK;
		}
		return B_BAD_VALUE;
	}

	virtual status_t GetNextChunk(void* cookie, const void** chunkBuffer,
		size_t* chunkSize, media_header* header)
	{
		int64* position = static_cast<int64*>(cookie);
		if (*position >= frame_count)
			return B_LAST_BUFFER_ERROR;
		int64 frames = frame_count - *position;
		if (frames > kChunkFrames)
			frames = kChunkFrames;
		size_t bytes = (size_t)frames * channels * stored_bytes;
		ssize_t got = io->ReadAt(data_start + *position * channels * stored_bytes,
			stored.data(), bytes);
		if (got < 0)
			return (status_t)got;
		frames = got / (channels * stored_bytes);
		if (frames <= 0)
			return B_LAST_BUFFER_ERROR;

		const uint8_t* out = stored.data();
		size_t out_bytes = (size_t)frames * channels * stored_bytes;
		if (compand != 0) {
			int samples = (int)frames * (int)channels;
			int16_t* dest = reinterpret_cast<int16_t*>(pcm.data());
			for (int i = 0; i < samples; i++) {
				dest[i] = compand == kMulaw
					? expand_mulaw(stored[i]) : expand_alaw(stored[i]);
			}
			out = pcm.data();
			out_bytes = (size_t)samples * 2;
		}

		memset(header, 0, sizeof(*header));
		header->type = B_MEDIA_RAW_AUDIO;
		header->size_used = out_bytes;
		header->start_time = rate == 0 ? 0 : *position * 1000000LL / rate;
		header->file_pos = data_start + *position * channels * stored_bytes;
		*chunkBuffer = out;
		*chunkSize = out_bytes;
		*position += frames;
		return B_OK;
	}

private:
	BPositionIO* io;
	int64 data_start;
	int64 frame_count;
	uint32 rate;
	uint32 channels;
	uint32 stored_bytes;
	uint32 frame_bytes;
	uint32 sample_format;
	uint32 byte_order;
	uint32 compand;
	std::vector<uint8_t> stored;
	std::vector<uint8_t> pcm;
};

class AuPlugin : public ReaderPlugin {
public:
	virtual Reader* NewReader()
	{
		return new(std::nothrow) AuReader;
	}
};

}  // namespace

extern "C" __attribute__((visibility("default")))
MediaPlugin* instantiate_plugin()
{
	return new(std::nothrow) AuPlugin;
}
