#include "PixelConvert.h"

#include <cerrno>
#include <cstring>

#include <gtest/gtest.h>

namespace {

renku::Channel Ch(uint32_t offset, uint32_t length) {
	renku::Channel c;
	c.offset = offset;
	c.length = length;
	c.msbRight = 0;
	return c;
}

renku::NativePixelFormat Make(int bpp, renku::Channel red, renku::Channel green,
	renku::Channel blue, renku::Channel alpha) {
	renku::NativePixelFormat fmt;
	memset(&fmt, 0, sizeof(fmt));
	fmt.bitsPerPixel = bpp;
	fmt.red = red;
	fmt.green = green;
	fmt.blue = blue;
	fmt.alpha = alpha;
	return fmt;
}

renku::NativePixelFormat Bgra32() {
	return Make(32, Ch(16, 8), Ch(8, 8), Ch(0, 8), Ch(24, 8));
}

renku::NativePixelFormat Rgba32() {
	return Make(32, Ch(0, 8), Ch(8, 8), Ch(16, 8), Ch(24, 8));
}

renku::NativePixelFormat Bgr24() {
	return Make(24, Ch(16, 8), Ch(8, 8), Ch(0, 8), Ch(0, 0));
}

renku::NativePixelFormat Rgb24() {
	return Make(24, Ch(0, 8), Ch(8, 8), Ch(16, 8), Ch(0, 0));
}

renku::NativePixelFormat Rgb565() {
	return Make(16, Ch(11, 5), Ch(5, 6), Ch(0, 5), Ch(0, 0));
}

}  // namespace

TEST(PixelConvert, Bgra32Identity) {
	const uint32_t src[2] = {0xff102030u, 0xffaabbccu};
	uint8_t dst[8];
	memset(dst, 0, sizeof(dst));
	ASSERT_EQ(renku::ConvertRow(Bgra32(), src, dst, 2), 0);
	EXPECT_EQ(dst[0], 0x30);
	EXPECT_EQ(dst[1], 0x20);
	EXPECT_EQ(dst[2], 0x10);
	EXPECT_EQ(dst[3], 0xff);
	EXPECT_EQ(dst[4], 0xcc);
	EXPECT_EQ(dst[5], 0xbb);
	EXPECT_EQ(dst[6], 0xaa);
	EXPECT_EQ(dst[7], 0xff);
	EXPECT_TRUE(renku::IsBgr32(Bgra32()));
}

TEST(PixelConvert, Rgba32) {
	const uint32_t src = 0xff102030u;
	uint8_t dst[4];
	ASSERT_EQ(renku::ConvertRow(Rgba32(), &src, dst, 1), 0);
	uint32_t packed = 0;
	memcpy(&packed, dst, 4);
	EXPECT_EQ(packed, 0xff302010u);
	EXPECT_FALSE(renku::IsBgr32(Rgba32()));
}

TEST(PixelConvert, Bgr24) {
	const uint32_t src = 0xff102030u;
	uint8_t dst[3];
	ASSERT_EQ(renku::ConvertRow(Bgr24(), &src, dst, 1), 0);
	EXPECT_EQ(dst[0], 0x30);
	EXPECT_EQ(dst[1], 0x20);
	EXPECT_EQ(dst[2], 0x10);
}

TEST(PixelConvert, Rgb24) {
	const uint32_t src = 0xff102030u;
	uint8_t dst[3];
	ASSERT_EQ(renku::ConvertRow(Rgb24(), &src, dst, 1), 0);
	EXPECT_EQ(dst[0], 0x10);
	EXPECT_EQ(dst[1], 0x20);
	EXPECT_EQ(dst[2], 0x30);
}

TEST(PixelConvert, Rgb565) {
	const uint32_t src[2] = {0xff102030u, 0xffffffffu};
	uint8_t dst[4];
	ASSERT_EQ(renku::ConvertRow(Rgb565(), src, dst, 2), 0);
	// r 0x10 -> 2, g 0x20 -> 8, b 0x30 -> 6.  (2<<11)|(8<<5)|6 = 0x1106
	EXPECT_EQ(dst[0], 0x06);
	EXPECT_EQ(dst[1], 0x11);
	EXPECT_EQ(dst[2], 0xff);
	EXPECT_EQ(dst[3], 0xff);
}

TEST(PixelConvert, UnsupportedBpp) {
	// 32-bit channel offsets do not fit in an 8-bit pixel. A real 8-bit
	// layout (RGB332 below) does convert. Planar 4-bit stays unsupported.
	renku::NativePixelFormat fmt = Bgra32();
	fmt.bitsPerPixel = 8;
	uint8_t dst[4];
	const uint32_t src = 0xffffffffu;
	EXPECT_EQ(renku::ConvertRow(fmt, &src, dst, 1), -EOPNOTSUPP);
	EXPECT_EQ(renku::BytesPerPixel(fmt), 1);
	renku::NativePixelFormat planar = Bgra32();
	planar.bitsPerPixel = 4;
	EXPECT_EQ(renku::BytesPerPixel(planar), 0);
	EXPECT_EQ(renku::BytesPerPixel(Rgb565()), 2);
	EXPECT_EQ(renku::BytesPerPixel(Bgr24()), 3);
	EXPECT_EQ(renku::BytesPerPixel(Bgra32()), 4);
}

TEST(PixelConvert, Rgb332) {
	renku::NativePixelFormat fmt = Make(8, Ch(5, 3), Ch(2, 3), Ch(0, 2), Ch(0, 0));
	const uint32_t src = 0xff102030u;
	uint8_t dst = 0;
	ASSERT_EQ(renku::ConvertRow(fmt, &src, &dst, 1), 0);
	// r 0x10 -> 0, g 0x20 -> 1, b 0x30 -> 0. (0<<5)|(1<<2)|0 = 0x04
	EXPECT_EQ(dst, 0x04);
}

TEST(PixelConvert, Rgb555) {
	renku::NativePixelFormat fmt = Make(15, Ch(10, 5), Ch(5, 5), Ch(0, 5), Ch(0, 0));
	const uint32_t src = 0xff102030u;
	uint8_t dst[2];
	ASSERT_EQ(renku::ConvertRow(fmt, &src, dst, 1), 0);
	EXPECT_EQ(renku::BytesPerPixel(fmt), 2);
	// r 0x10 -> 2, g 0x20 -> 4, b 0x30 -> 6. (2<<10)|(4<<5)|6 = 0x886
	EXPECT_EQ(dst[0], 0x86);
	EXPECT_EQ(dst[1], 0x08);
}

TEST(BlitRects, FastPathCopiesSpanOnly) {
	uint32_t src[4] = {0x11111111u, 0xff102030u, 0xff405060u, 0x22222222u};
	uint8_t dst[16];
	memset(dst, 0xee, sizeof(dst));
	renku::Rect rect;
	rect.left = 1;
	rect.top = 0;
	rect.right = 3;
	rect.bottom = 1;
	ASSERT_EQ(renku::BlitRects(Bgra32(), src, 16, dst, 16, 4, 1, &rect, 1), 0);
	EXPECT_EQ(dst[0], 0xee);
	EXPECT_EQ(dst[4], 0x30);
	EXPECT_EQ(dst[5], 0x20);
	EXPECT_EQ(dst[6], 0x10);
	EXPECT_EQ(dst[7], 0xff);
	EXPECT_EQ(dst[8], 0x60);
	EXPECT_EQ(dst[9], 0x50);
	EXPECT_EQ(dst[10], 0x40);
	EXPECT_EQ(dst[11], 0xff);
	EXPECT_EQ(dst[12], 0xee);
}

TEST(BlitRects, ClipsAndConverts) {
	uint32_t src[8];
	for (int i = 0; i < 8; i++)
		src[i] = 0xff102030u;
	uint8_t dst[8 * 4];
	memset(dst, 0xee, sizeof(dst));
	renku::Rect rect;
	rect.left = -2;
	rect.top = -1;
	rect.right = 1;
	rect.bottom = 3;
	ASSERT_EQ(renku::BlitRects(Rgba32(), src, 16, dst, 16, 4, 2, &rect, 1), 0);
	// Only column 0 of both rows is inside the 4x2 buffer.
	EXPECT_EQ(dst[0], 0x10);
	EXPECT_EQ(dst[1], 0x20);
	EXPECT_EQ(dst[2], 0x30);
	EXPECT_EQ(dst[3], 0xff);
	EXPECT_EQ(dst[4], 0xee);
	EXPECT_EQ(dst[16], 0x10);
	EXPECT_EQ(dst[20], 0xee);
}

TEST(BlitRects, NullRectsMeansFullScreen) {
	uint32_t src[2] = {0xff0000ffu, 0xff00ff00u};
	uint8_t dst[8];
	memset(dst, 0, sizeof(dst));
	ASSERT_EQ(renku::BlitRects(Bgra32(), src, 8, dst, 8, 2, 1, nullptr, 0), 0);
	EXPECT_EQ(dst[0], 0xff);
	EXPECT_EQ(dst[1], 0x00);
	EXPECT_EQ(dst[2], 0x00);
	EXPECT_EQ(dst[4], 0x00);
	EXPECT_EQ(dst[5], 0xff);
	EXPECT_EQ(dst[6], 0x00);
}
