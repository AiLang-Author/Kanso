#include "FramebufferPick.h"

#include <cstring>

#include <gtest/gtest.h>

TEST(FramebufferMode, FallbackIsVgaOrSmaller) {
	EXPECT_TRUE(kanso::FramebufferModeIsFallback(640, 480));
	EXPECT_TRUE(kanso::FramebufferModeIsFallback(320, 200));
	EXPECT_FALSE(kanso::FramebufferModeIsFallback(800, 600));
	EXPECT_FALSE(kanso::FramebufferModeIsFallback(1024, 768));
	EXPECT_FALSE(kanso::FramebufferModeIsFallback(0, 0));
}

TEST(FramebufferMode, MissingEdidIs1024x768) {
	kanso::FramebufferMode mode;
	kanso::FramebufferPreferredMode(nullptr, 0, &mode);
	EXPECT_EQ(mode.width, 1024);
	EXPECT_EQ(mode.height, 768);

	unsigned char junk[128];
	std::memset(junk, 0, sizeof(junk));
	kanso::FramebufferPreferredMode(junk, sizeof(junk), &mode);
	EXPECT_EQ(mode.width, 1024);
	EXPECT_EQ(mode.height, 768);
}

TEST(FramebufferMode, DetailedTimingWins) {
	unsigned char edid[128];
	std::memset(edid, 0, sizeof(edid));
	edid[0] = 0x00;
	edid[1] = 0xff;
	edid[2] = 0xff;
	edid[3] = 0xff;
	edid[4] = 0xff;
	edid[5] = 0xff;
	edid[6] = 0xff;
	edid[7] = 0x00;
	edid[54] = 0x01;
	edid[56] = 0x00;
	edid[58] = 0x50;
	edid[59] = 0x00;
	edid[61] = 0x40;
	kanso::FramebufferMode mode;
	kanso::FramebufferPreferredMode(edid, sizeof(edid), &mode);
	EXPECT_EQ(mode.width, 1280);
	EXPECT_EQ(mode.height, 1024);

	edid[54] = 0x00;
	kanso::FramebufferPreferredMode(edid, sizeof(edid), &mode);
	EXPECT_EQ(mode.width, 1024);
	EXPECT_EQ(mode.height, 768);
}
