#include "../common/HelperLoad.h"

#include <new>

extern "C" {
#include <libswscale/swscale.h>
}

struct Scale {
	SwsContext* sws;
	int src_h;
};

extern "C" __attribute__((visibility("default")))
void* renku_scale_open(const ScaleOpen* request)
{
	if (request == NULL || request->src_w < 1 || request->src_h < 1
		|| request->dst_w < 1 || request->dst_h < 1) {
		return NULL;
	}
	SwsContext* sws = sws_getContext(request->src_w, request->src_h,
		static_cast<AVPixelFormat>(request->src_fmt),
		request->dst_w, request->dst_h,
		static_cast<AVPixelFormat>(request->dst_fmt),
		SWS_BILINEAR, NULL, NULL, NULL);
	if (sws == NULL)
		return NULL;
	Scale* state = new(std::nothrow) Scale();
	if (state == NULL) {
		sws_freeContext(sws);
		return NULL;
	}
	state->sws = sws;
	state->src_h = request->src_h;
	return state;
}

extern "C" __attribute__((visibility("default")))
int renku_scale_convert(void* context, const uint8_t* const src_planes[4],
	const int src_stride[4], uint8_t* dst, int dst_stride)
{
	if (context == NULL || src_planes == NULL || src_stride == NULL || dst == NULL)
		return -1;
	Scale* state = static_cast<Scale*>(context);
	uint8_t* dst_planes[4] = { dst, NULL, NULL, NULL };
	int dst_strides[4] = { dst_stride, 0, 0, 0 };
	int rows = sws_scale(state->sws, src_planes, src_stride, 0, state->src_h,
		dst_planes, dst_strides);
	return rows > 0 ? 0 : -1;
}

extern "C" __attribute__((visibility("default")))
void renku_scale_close(void* context)
{
	if (context == NULL)
		return;
	Scale* state = static_cast<Scale*>(context);
	sws_freeContext(state->sws);
	delete state;
}
