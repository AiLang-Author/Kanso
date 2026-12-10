#include "DecoderAddOn.h"

#include <new>

extern "C" {
#include <libavcodec/avcodec.h>
}

extern "C" __attribute__((visibility("default")))
MediaPlugin* instantiate_plugin()
{
	return new(std::nothrow) OneDecoderPlugin(KANSO_CODEC_ID,
		KANSO_CODEC_SHORT, KANSO_CODEC_PRETTY);
}
