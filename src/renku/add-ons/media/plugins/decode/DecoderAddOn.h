#pragma once

#include <DecoderPlugin.h>

class OneDecoderPlugin : public DecoderPlugin {
public:
	OneDecoderPlugin(int codec_id, const char* short_name, const char* pretty);

	virtual Decoder* NewDecoder(uint index);
	virtual status_t GetSupportedFormats(media_format** formats, size_t* count);

private:
	int codec_id;
	char short_name[32];
	char pretty[96];
	alignas(media_format) unsigned char storage[sizeof(media_format)];
};
