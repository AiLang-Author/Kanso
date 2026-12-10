#include "PointerTracker.h"

#include <gtest/gtest.h>

TEST(PointerTracker, ClampsToScreen) {
	kanso::PointerTracker pointer;
	pointer.SetScreen(100, 50);
	pointer.Move(-5, 10);
	EXPECT_EQ(pointer.X(), 0);
	EXPECT_EQ(pointer.Y(), 10);

	pointer.Move(1000, 1000);
	EXPECT_EQ(pointer.X(), 99);
	EXPECT_EQ(pointer.Y(), 49);

	pointer.SetAbs(150.f, -3.f);
	EXPECT_EQ(pointer.X(), 99);
	EXPECT_EQ(pointer.Y(), 0);

	pointer.Place(40, 10);
	EXPECT_EQ(pointer.X(), 40);
	EXPECT_EQ(pointer.Y(), 10);

	pointer.SetScreen(10, 10);
	EXPECT_EQ(pointer.X(), 9);
	EXPECT_EQ(pointer.Y(), 9);

	pointer.SetScreen(0, 0);
	EXPECT_EQ(pointer.X(), 0);
	EXPECT_EQ(pointer.Y(), 0);
}
