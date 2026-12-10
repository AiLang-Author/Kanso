#include "VideoPresent.h"

#include <string.h>

#include <gtest/gtest.h>

namespace {

constexpr uint32_t kWidth = 4;
constexpr uint32_t kHeight = 2;
constexpr uint32_t kRow = kWidth * 4;

void
fill_solid(uint8_t* bgra, uint32_t stride, uint8_t b, uint8_t g, uint8_t r,
	uint8_t a)
{
	for (uint32_t y = 0; y < kHeight; y++) {
		uint8_t* row = bgra + static_cast<size_t>(y) * stride;
		for (uint32_t x = 0; x < kWidth; x++) {
			row[x * 4 + 0] = b;
			row[x * 4 + 1] = g;
			row[x * 4 + 2] = r;
			row[x * 4 + 3] = a;
		}
	}
}

bool
is_solid(const uint8_t* bgra, uint32_t stride, uint8_t b, uint8_t g, uint8_t r,
	uint8_t a)
{
	for (uint32_t y = 0; y < kHeight; y++) {
		const uint8_t* row = bgra + static_cast<size_t>(y) * stride;
		for (uint32_t x = 0; x < kWidth; x++) {
			if (row[x * 4 + 0] != b || row[x * 4 + 1] != g
				|| row[x * 4 + 2] != r || row[x * 4 + 3] != a)
				return false;
		}
	}
	return true;
}

}  // namespace

TEST(VideoPresent, NewestDueFrameIsShown)
{
	constexpr uint32_t kSlots = 4;
	constexpr uint32_t kSrcStride = kRow + 4;
	constexpr uint32_t kDstStride = kRow + 8;

	renku::media::VideoPool pool;
	ASSERT_EQ(renku::media::video_pool_create(kSlots, kWidth, kHeight, &pool),
		B_OK);
	renku::media::ConnectionRing ring;
	ASSERT_EQ(renku::media::ring_create(kSlots, sizeof(renku::media::VideoDesc),
		&ring), B_OK);

	uint8_t frame[kHeight * kSrcStride];
	const uint8_t colors[3][4] = {
		{0x10, 0x20, 0x30, 0x40},
		{0x11, 0x22, 0x33, 0x44},
		{0x55, 0x66, 0x77, 0x88},
	};
	const int64_t pts[3] = {0, 1000, 5000};
	for (int i = 0; i < 3; i++) {
		memset(frame, 0xFF, sizeof(frame));
		fill_solid(frame, kSrcStride, colors[i][0], colors[i][1], colors[i][2],
			colors[i][3]);
		ASSERT_EQ(renku::media::video_publish(&ring, &pool, pts[i], frame,
			kWidth, kHeight, kSrcStride), B_OK);
	}

	renku::media::VideoPresent present = {};
	present.descs = &ring;
	present.pool = &pool;

	uint8_t dst[kHeight * kDstStride];
	memset(dst, 0xAB, sizeof(dst));
	renku::media::VideoDesc shown = {};
	ASSERT_EQ(renku::media::video_present_frame(&present, 1000, dst, kDstStride,
		&shown), B_OK);
	EXPECT_EQ(shown.pts_us, 1000);
	EXPECT_EQ(shown.format, static_cast<uint32_t>(renku::media::VIDEO_BGRA));
	EXPECT_TRUE(is_solid(dst, kDstStride, colors[1][0], colors[1][1],
		colors[1][2], colors[1][3]));
	for (uint32_t y = 0; y < kHeight; y++) {
		const uint8_t* pad = dst + static_cast<size_t>(y) * kDstStride + kRow;
		for (uint32_t i = 0; i < kDstStride - kRow; i++)
			EXPECT_EQ(pad[i], 0xAB);
	}
	EXPECT_TRUE(present.hasHeld);
	EXPECT_EQ(present.held.pts_us, 5000);

	memset(dst, 0xCD, sizeof(dst));
	uint8_t unchanged[sizeof(dst)];
	memcpy(unchanged, dst, sizeof(dst));
	EXPECT_EQ(renku::media::video_present_frame(&present, 2000, dst, kDstStride,
		&shown), B_WOULD_BLOCK);
	EXPECT_EQ(memcmp(dst, unchanged, sizeof(dst)), 0);
	EXPECT_TRUE(present.hasHeld);
	EXPECT_EQ(present.held.pts_us, 5000);

	ASSERT_EQ(renku::media::video_present_frame(&present, 5000, dst, kDstStride,
		&shown), B_OK);
	EXPECT_EQ(shown.pts_us, 5000);
	EXPECT_TRUE(is_solid(dst, kDstStride, colors[2][0], colors[2][1],
		colors[2][2], colors[2][3]));
	EXPECT_FALSE(present.hasHeld);

	renku::media::ring_close(&ring);
	renku::media::video_pool_close(&pool);
}

TEST(VideoPresent, FullRingWouldBlock)
{
	constexpr uint32_t kSlots = 2;
	renku::media::VideoPool pool;
	ASSERT_EQ(renku::media::video_pool_create(kSlots, kWidth, kHeight, &pool),
		B_OK);
	renku::media::ConnectionRing ring;
	ASSERT_EQ(renku::media::ring_create(kSlots, sizeof(renku::media::VideoDesc),
		&ring), B_OK);

	uint8_t frame[kHeight * kRow];
	memset(frame, 0x7E, sizeof(frame));
	for (uint32_t i = 0; i < kSlots; i++) {
		ASSERT_EQ(renku::media::video_publish(&ring, &pool, static_cast<int64_t>(i),
			frame, kWidth, kHeight, kRow), B_OK);
	}
	EXPECT_EQ(renku::media::video_publish(&ring, &pool, 99, frame, kWidth,
		kHeight, kRow), B_WOULD_BLOCK);

	renku::media::ring_close(&ring);
	renku::media::video_pool_close(&pool);
}

TEST(VideoPresent, ZeroWidthPoolRejected)
{
	renku::media::VideoPool pool;
	EXPECT_EQ(renku::media::video_pool_create(2, 0, 2, &pool), B_BAD_VALUE);
}
