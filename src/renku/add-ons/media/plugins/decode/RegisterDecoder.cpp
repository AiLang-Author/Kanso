#include "DecoderAddOn.h"

#include <new>

extern "C" {
#include <libavcodec/avcodec.h>
}

extern "C" __attribute__((visibility("default")))
MediaPlugin* instantiate_plugin()
{
	return new(std::nothrow) OneDecoderPlugin(RENKU_CODEC_ID,
		RENKU_CODEC_SHORT, RENKU_CODEC_PRETTY);
}
