#pragma once

#include "Rect.h"

#include <cstdint>

namespace kanso {

// One channel of a framebuffer pixel, as reported by fb_bitfield.
struct Channel {
	uint32_t offset;
	uint32_t length;
	uint32_t msbRight;
};

// Native framebuffer layout. Never assume BGRA; the driver fills this in.
struct NativePixelFormat {
	int bitsPerPixel;
	Channel red;
	Channel green;
	Channel blue;
	Channel alpha;
};

// Bytes per pixel for a supported format, or 0.
int BytesPerPixel(const NativePixelFormat& fmt);

// True when a row can be memcpy'd from a B_RGB32 back buffer.
// B_RGB32 is little-endian B,G,R,A (byte0 = blue).
bool IsBgr32(const NativePixelFormat& fmt);

// Convert count B_RGB32 pixels (0xAARRGGBB) into the native layout.
// Returns 0, or -EOPNOTSUPP / -EINVAL.
int ConvertRow(const NativePixelFormat& fmt, const uint32_t* src, uint8_t* dst,
	int count);

// Copy damaged rects from a B_RGB32 back buffer into a native framebuffer.
// rects == null or rectCount <= 0 means the whole width x height.
// Returns 0, or -EOPNOTSUPP / -EINVAL.
int BlitRects(const NativePixelFormat& fmt, const uint32_t* src,
	int srcStrideBytes, uint8_t* dst, int dstStrideBytes, int width, int height,
	const Rect* rects, int rectCount);

}  // namespace kanso
