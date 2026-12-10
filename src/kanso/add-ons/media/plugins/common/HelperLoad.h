#pragma once

#include <stdint.h>

/* Plain ints so the avcodec piece can load resample and scale without
 * including their headers or linking their libraries. Sample and pixel
 * format numbers are the AVSampleFormat and AVPixelFormat values.
 */

struct ResampleOpen {
	int in_rate;
	int out_rate;
	int in_channels;
	int out_channels;
	int in_fmt;
	int out_fmt;
};

struct ScaleOpen {
	int src_w;
	int src_h;
	int src_fmt;
	int dst_w;
	int dst_h;
	int dst_fmt;
};

typedef void* (*KansoResampleOpenFn)(const ResampleOpen* request);
typedef int (*KansoResampleConvertFn)(void* context,
	const uint8_t* const* in_planes, int in_frames, uint8_t* out,
	int out_capacity, int* out_frames);
typedef void (*KansoResampleCloseFn)(void* context);

typedef void* (*KansoScaleOpenFn)(const ScaleOpen* request);
typedef int (*KansoScaleConvertFn)(void* context,
	const uint8_t* const src_planes[4], const int src_stride[4],
	uint8_t* dst, int dst_stride);
typedef void (*KansoScaleCloseFn)(void* context);

void* kanso_load_resample(void);
void* kanso_load_scale(void);
KansoResampleOpenFn kanso_resample_open_fn(void);
KansoResampleConvertFn kanso_resample_convert_fn(void);
KansoResampleCloseFn kanso_resample_close_fn(void);
KansoScaleOpenFn kanso_scale_open_fn(void);
KansoScaleConvertFn kanso_scale_convert_fn(void);
KansoScaleCloseFn kanso_scale_close_fn(void);
