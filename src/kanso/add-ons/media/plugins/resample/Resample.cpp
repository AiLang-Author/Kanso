#include "../common/CodecCompat.h"
#include "../common/HelperLoad.h"

#include <new>
#include <stdlib.h>

extern "C" {
#include <libswresample/swresample.h>
}

struct Resample {
	SwrContext* swr;
};

extern "C" __attribute__((visibility("default")))
void* kanso_resample_open(const ResampleOpen* request)
{
	if (request == NULL || request->in_rate < 1 || request->out_rate < 1
		|| request->in_channels < 1 || request->out_channels < 1) {
		return NULL;
	}
	SwrContext* swr = NULL;
	int err = 0;
#if LIBAVCODEC_VERSION_MAJOR >= 59
	AVChannelLayout in_layout;
	AVChannelLayout out_layout;
	av_channel_layout_default(&in_layout, request->in_channels);
	av_channel_layout_default(&out_layout, request->out_channels);
	err = swr_alloc_set_opts2(&swr, &out_layout,
		static_cast<AVSampleFormat>(request->out_fmt), request->out_rate,
		&in_layout, static_cast<AVSampleFormat>(request->in_fmt),
		request->in_rate, 0, NULL);
	av_channel_layout_uninit(&in_layout);
	av_channel_layout_uninit(&out_layout);
	if (err < 0 || swr == NULL)
		return NULL;
#else
	swr = swr_alloc_set_opts(NULL,
		av_get_default_channel_layout(request->out_channels),
		static_cast<AVSampleFormat>(request->out_fmt), request->out_rate,
		av_get_default_channel_layout(request->in_channels),
		static_cast<AVSampleFormat>(request->in_fmt), request->in_rate,
		0, NULL);
	if (swr == NULL)
		return NULL;
#endif
	if (swr_init(swr) < 0) {
		swr_free(&swr);
		return NULL;
	}
	Resample* state = new(std::nothrow) Resample();
	if (state == NULL) {
		swr_free(&swr);
		return NULL;
	}
	state->swr = swr;
	return state;
}

extern "C" __attribute__((visibility("default")))
int kanso_resample_convert(void* context, const uint8_t* const* in_planes,
	int in_frames, uint8_t* out, int out_capacity, int* out_frames)
{
	if (context == NULL || out == NULL || out_frames == NULL || out_capacity < 1)
		return -1;
	Resample* state = static_cast<Resample*>(context);
	const uint8_t** input = NULL;
	int input_frames = 0;
	if (in_frames > 0 && in_planes != NULL) {
		input = const_cast<const uint8_t**>(in_planes);
		input_frames = in_frames;
	}
	uint8_t* planes[1] = { out };
	int got = swr_convert(state->swr, planes, out_capacity, input, input_frames);
	if (got < 0)
		return -1;
	*out_frames = got;
	return 0;
}

extern "C" __attribute__((visibility("default")))
void kanso_resample_close(void* context)
{
	if (context == NULL)
		return;
	Resample* state = static_cast<Resample*>(context);
	swr_free(&state->swr);
	delete state;
}
