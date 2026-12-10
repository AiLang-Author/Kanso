#include <DecoderPlugin.h>

#include <new>
#include <stdio.h>
#include <string.h>

#include <vector>

namespace {

int sample_size(uint32 format)
{
	int size = (int)(format & 0xf);
	if (size != 1 && size != 2 && size != 4 && size != 8)
		return 0;
	return size;
}

void copy_samples(uint8_t* dest, const uint8_t* src, int sample_bytes,
	int count, bool swap)
{
	if (!swap) {
		memcpy(dest, src, (size_t)sample_bytes * (size_t)count);
		return;
	}
	for (int i = 0; i < count; i++) {
		for (int byte = 0; byte < sample_bytes; byte++)
			dest[byte] = src[sample_bytes - 1 - byte];
		dest += sample_bytes;
		src += sample_bytes;
	}
}

class RawDecoder : public Decoder {
public:
	RawDecoder()
		:
		rate(0),
		channels(0),
		format(0),
		sample_bytes(0),
		swap(false),
		pending_off(0),
		pending_time(0)
	{
	}

	virtual void GetCodecInfo(media_codec_info* info)
	{
		memset(info, 0, sizeof(*info));
		snprintf(info->short_name, sizeof(info->short_name), "raw");
		snprintf(info->pretty_name, sizeof(info->pretty_name), "Raw audio");
	}

	virtual status_t Setup(media_format* encoded, const void* infoBuffer,
		size_t infoSize)
	{
		(void)infoBuffer;
		(void)infoSize;
		if (encoded->type != B_MEDIA_RAW_AUDIO)
			return B_ERROR;
		rate = encoded->u.raw_audio.frame_rate;
		channels = encoded->u.raw_audio.channel_count;
		format = encoded->u.raw_audio.format;
		sample_bytes = sample_size(format);
		if (rate <= 0 || channels == 0 || sample_bytes == 0)
			return B_ERROR;
		uint32 order = encoded->u.raw_audio.byte_order;
		swap = sample_bytes > 1 && order == B_MEDIA_BIG_ENDIAN;
		pending.clear();
		pending_off = 0;
		return B_OK;
	}

	virtual status_t NegotiateOutputFormat(media_format* decoded)
	{
		decoded->type = B_MEDIA_RAW_AUDIO;
		memset(&decoded->u.raw_audio, 0, sizeof(decoded->u.raw_audio));
		decoded->u.raw_audio.frame_rate = rate;
		decoded->u.raw_audio.channel_count = channels;
		decoded->u.raw_audio.format = format;
		decoded->u.raw_audio.byte_order = B_MEDIA_LITTLE_ENDIAN;
		decoded->u.raw_audio.buffer_size =
			(size_t)channels * (size_t)sample_bytes * 1024;
		return B_OK;
	}

	virtual status_t SeekedTo(int64 frame, bigtime_t time)
	{
		(void)frame;
		(void)time;
		pending.clear();
		pending_off = 0;
		return B_OK;
	}

	virtual status_t Decode(void* buffer, int64* frameCount,
		media_header* header, media_decode_info* info)
	{
		(void)info;
		if (frameCount == NULL || *frameCount <= 0)
			return B_BAD_VALUE;
		int64 want = *frameCount;
		int64 got = 0;
		uint8_t* dest = static_cast<uint8_t*>(buffer);
		int frame_bytes = sample_bytes * (int)channels;
		bigtime_t start = 0;
		bool have_start = false;

		while (got < want) {
			if (pending_off >= pending.size()) {
				const void* chunk = NULL;
				size_t chunk_size = 0;
				media_header chunk_header;
				status_t status = GetNextChunk(&chunk, &chunk_size,
					&chunk_header);
				if (status != B_OK) {
					if (got > 0)
						break;
					return status;
				}
				pending.assign(static_cast<const uint8_t*>(chunk),
					static_cast<const uint8_t*>(chunk) + chunk_size);
				pending_off = 0;
				pending_time = chunk_header.start_time;
			}
			if (!have_start) {
				int64 skipped = (int64)pending_off / frame_bytes;
				start = pending_time;
				if (rate > 0)
					start += (bigtime_t)(skipped * 1000000.0 / rate);
				have_start = true;
			}
			int64 have = (int64)(pending.size() - pending_off) / frame_bytes;
			if (have <= 0) {
				pending_off = pending.size();
				continue;
			}
			int64 take = have < (want - got) ? have : want - got;
			copy_samples(dest + got * frame_bytes, pending.data() + pending_off,
				sample_bytes, (int)(take * channels), swap);
			pending_off += (size_t)take * (size_t)frame_bytes;
			got += take;
		}

		memset(header, 0, sizeof(*header));
		header->type = B_MEDIA_RAW_AUDIO;
		header->start_time = start;
		header->size_used = (size_t)got * (size_t)frame_bytes;
		*frameCount = got;
		return got > 0 ? B_OK : B_LAST_BUFFER_ERROR;
	}

private:
	float rate;
	uint32 channels;
	uint32 format;
	int sample_bytes;
	bool swap;
	std::vector<uint8_t> pending;
	size_t pending_off;
	bigtime_t pending_time;
};

class RawPlugin : public DecoderPlugin {
public:
	virtual Decoder* NewDecoder(uint index)
	{
		if (index != 0)
			return NULL;
		return new(std::nothrow) RawDecoder;
	}

	virtual status_t GetSupportedFormats(media_format** formats, size_t* count)
	{
		memset(storage, 0, sizeof(storage));
		media_format* format = reinterpret_cast<media_format*>(storage);
		format->type = B_MEDIA_RAW_AUDIO;
		*formats = format;
		*count = 1;
		return B_OK;
	}

private:
	alignas(media_format) unsigned char storage[sizeof(media_format)];
};

}  // namespace

extern "C" __attribute__((visibility("default")))
MediaPlugin* instantiate_plugin()
{
	return new(std::nothrow) RawPlugin;
}
