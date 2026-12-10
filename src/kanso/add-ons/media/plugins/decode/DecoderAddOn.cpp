#include "DecoderAddOn.h"

#include "../common/CodecMap.h"
#include "../common/DecodeLoop.h"

#include <new>
#include <stdio.h>
#include <string.h>

namespace {

class OneDecoder : public Decoder {
public:
	OneDecoder(int codec_id, const char* short_name, const char* pretty)
		:
		codec_id(codec_id),
		loop(NULL)
	{
		snprintf(this->short_name, sizeof(this->short_name), "%s", short_name);
		snprintf(this->pretty, sizeof(this->pretty), "%s", pretty);
	}

	virtual ~OneDecoder()
	{
		decode_loop_close(loop);
	}

	virtual void GetCodecInfo(media_codec_info* info)
	{
		memset(info, 0, sizeof(*info));
		snprintf(info->pretty_name, sizeof(info->pretty_name), "%s", pretty);
		snprintf(info->short_name, sizeof(info->short_name), "%s", short_name);
	}

	virtual status_t Setup(media_format* encoded, const void* extra,
		size_t extra_size)
	{
		status_t error = B_OK;
		loop = decode_loop_open(codec_id, encoded, extra, extra_size, &error);
		return error;
	}

	virtual status_t NegotiateOutputFormat(media_format* decoded)
	{
		return decode_loop_negotiate(loop, decoded);
	}

	virtual status_t SeekedTo(int64 frame, bigtime_t time)
	{
		(void)frame;
		(void)time;
		return decode_loop_seek(loop);
	}

	virtual status_t Decode(void* buffer, int64* frame_count,
		media_header* header, media_decode_info* info)
	{
		(void)info;
		return decode_loop_pull(loop, this, buffer, frame_count, header);
	}

private:
	int codec_id;
	char short_name[32];
	char pretty[96];
	DecodeLoop* loop;
};

}

OneDecoderPlugin::OneDecoderPlugin(int codec_id, const char* short_name,
	const char* pretty)
	:
	codec_id(codec_id)
{
	snprintf(this->short_name, sizeof(this->short_name), "%s", short_name);
	snprintf(this->pretty, sizeof(this->pretty), "%s", pretty);
}

Decoder*
OneDecoderPlugin::NewDecoder(uint index)
{
	if (index != 0)
		return NULL;
	return new(std::nothrow) OneDecoder(codec_id, short_name, pretty);
}

status_t
OneDecoderPlugin::GetSupportedFormats(media_format** formats, size_t* count)
{
	*formats = NULL;
	*count = 0;
	if (avcodec_find_decoder(static_cast<AVCodecID>(codec_id)) == NULL)
		return B_ERROR;
	media_format* format = reinterpret_cast<media_format*>(storage);
	format_set_codec(format, codec_id);
	*formats = format;
	*count = 1;
	return B_OK;
}
