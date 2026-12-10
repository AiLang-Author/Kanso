#include "PixelConvert.h"

#include <cerrno>
#include <cstring>

namespace renku {

namespace {

bool ChannelOk(const Channel& ch, int bpp) {
	if (ch.length == 0)
		return true;
	if (ch.length > 16 || ch.offset >= 32)
		return false;
	if ((int)ch.offset + (int)ch.length > bpp)
		return false;
	return true;
}

bool FormatOk(const NativePixelFormat& fmt) {
	if (BytesPerPixel(fmt) == 0)
		return false;
	return ChannelOk(fmt.red, fmt.bitsPerPixel)
		&& ChannelOk(fmt.green, fmt.bitsPerPixel)
		&& ChannelOk(fmt.blue, fmt.bitsPerPixel)
		&& ChannelOk(fmt.alpha, fmt.bitsPerPixel);
}

uint32_t ChannelBits(uint8_t value, const Channel& ch) {
	if (ch.length == 0 || ch.length > 16 || ch.offset >= 32)
		return 0;
	uint32_t v;
	if (ch.length >= 8)
		v = (uint32_t)value << (ch.length - 8);
	else
		v = (uint32_t)value >> (8 - ch.length);
	uint32_t mask = (1u << ch.length) - 1u;
	v &= mask;
	if (ch.msbRight && ch.length > 1) {
		uint32_t rev = 0;
		for (uint32_t i = 0; i < ch.length; i++) {
			if (v & (1u << i))
				rev |= 1u << (ch.length - 1 - i);
		}
		v = rev;
	}
	return v << ch.offset;
}

}  // namespace

int BytesPerPixel(const NativePixelFormat& fmt) {
	if (fmt.bitsPerPixel == 32)
		return 4;
	if (fmt.bitsPerPixel == 24)
		return 3;
	if (fmt.bitsPerPixel == 16 || fmt.bitsPerPixel == 15)
		return 2;
	if (fmt.bitsPerPixel == 8)
		return 1;
	return 0;
}

bool IsBgr32(const NativePixelFormat& fmt) {
	if (fmt.bitsPerPixel != 32)
		return false;
	if (fmt.blue.offset != 0 || fmt.blue.length != 8 || fmt.blue.msbRight != 0)
		return false;
	if (fmt.green.offset != 8 || fmt.green.length != 8 || fmt.green.msbRight != 0)
		return false;
	if (fmt.red.offset != 16 || fmt.red.length != 8 || fmt.red.msbRight != 0)
		return false;
	if (fmt.alpha.msbRight != 0)
		return false;
	if (fmt.alpha.length == 0)
		return true;
	return fmt.alpha.offset == 24 && fmt.alpha.length == 8;
}

int ConvertRow(const NativePixelFormat& fmt, const uint32_t* src, uint8_t* dst,
	int count) {
	if (count < 0)
		return -EINVAL;
	if (!FormatOk(fmt))
		return -EOPNOTSUPP;
	if (count == 0)
		return 0;
	if (src == nullptr || dst == nullptr)
		return -EINVAL;
	const int bpp = BytesPerPixel(fmt);
	for (int i = 0; i < count; i++) {
		uint32_t p = src[i];
		uint8_t b = (uint8_t)(p & 0xff);
		uint8_t g = (uint8_t)((p >> 8) & 0xff);
		uint8_t r = (uint8_t)((p >> 16) & 0xff);
		uint8_t a = (uint8_t)((p >> 24) & 0xff);
		uint32_t pix = ChannelBits(r, fmt.red) | ChannelBits(g, fmt.green)
			| ChannelBits(b, fmt.blue) | ChannelBits(a, fmt.alpha);
		for (int byte = 0; byte < bpp; byte++)
			dst[i * bpp + byte] = (uint8_t)((pix >> (8 * byte)) & 0xff);
	}
	return 0;
}

int BlitRects(const NativePixelFormat& fmt, const uint32_t* src,
	int srcStrideBytes, uint8_t* dst, int dstStrideBytes, int width, int height,
	const Rect* rects, int rectCount) {
	if (width < 0 || height < 0)
		return -EINVAL;
	if (width == 0 || height == 0)
		return 0;
	if (!FormatOk(fmt))
		return -EOPNOTSUPP;
	if (src == nullptr || dst == nullptr)
		return -EINVAL;
	if (rectCount > 0 && rects == nullptr)
		return -EINVAL;
	const int bpp = BytesPerPixel(fmt);
	if (srcStrideBytes < width * 4 || dstStrideBytes < width * bpp)
		return -EINVAL;

	Rect full;
	full.left = 0;
	full.top = 0;
	full.right = width;
	full.bottom = height;
	const Rect* use = rects;
	int n = rectCount;
	if (rects == nullptr || rectCount <= 0) {
		use = &full;
		n = 1;
	}

	const bool fast = IsBgr32(fmt);
	for (int i = 0; i < n; i++) {
		int left = use[i].left;
		int top = use[i].top;
		int right = use[i].right;
		int bottom = use[i].bottom;
		if (left < 0)
			left = 0;
		if (top < 0)
			top = 0;
		if (right > width)
			right = width;
		if (bottom > height)
			bottom = height;
		if (left >= right || top >= bottom)
			continue;
		int span = right - left;
		for (int y = top; y < bottom; y++) {
			const uint8_t* srcBytes = reinterpret_cast<const uint8_t*>(src)
				+ (size_t)y * (size_t)srcStrideBytes;
			const uint32_t* srow = reinterpret_cast<const uint32_t*>(srcBytes) + left;
			uint8_t* drow = dst + (size_t)y * (size_t)dstStrideBytes
				+ (size_t)left * (size_t)bpp;
			if (fast) {
				memcpy(drow, srow, (size_t)span * 4u);
			} else {
				int rc = ConvertRow(fmt, srow, drow, span);
				if (rc != 0)
					return rc;
			}
		}
	}
	return 0;
}

}  // namespace renku
