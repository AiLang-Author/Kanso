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

typedef void* (*RenkuResampleOpenFn)(const ResampleOpen* request);
typedef int (*RenkuResampleConvertFn)(void* context,
	const uint8_t* const* in_planes, int in_frames, uint8_t* out,
	int out_capacity, int* out_frames);
typedef void (*RenkuResampleCloseFn)(void* context);

typedef void* (*RenkuScaleOpenFn)(const ScaleOpen* request);
typedef int (*RenkuScaleConvertFn)(void* context,
	const uint8_t* const src_planes[4], const int src_stride[4],
	uint8_t* dst, int dst_stride);
typedef void (*RenkuScaleCloseFn)(void* context);

void* renku_load_resample(void);
void* renku_load_scale(void);
RenkuResampleOpenFn renku_resample_open_fn(void);
RenkuResampleConvertFn renku_resample_convert_fn(void);
RenkuResampleCloseFn renku_resample_close_fn(void);
RenkuScaleOpenFn renku_scale_open_fn(void);
RenkuScaleConvertFn renku_scale_convert_fn(void);
RenkuScaleCloseFn renku_scale_close_fn(void);
