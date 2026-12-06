#include "KeyMap.h"

#include <linux/input-event-codes.h>

#include <gtest/gtest.h>

TEST(KeyMap, KnownCodes) {
	renku::KeyMap map;
	EXPECT_EQ(map.HaikuCode(KEY_A), 0x3cu);
	EXPECT_EQ(map.HaikuCode(KEY_ESC), 0x01u);
	EXPECT_EQ(map.HaikuCode(KEY_LEFTSHIFT), 0x4bu);
	EXPECT_EQ(map.HaikuCode(KEY_RIGHTSHIFT), 0x56u);
	EXPECT_EQ(map.HaikuCode(KEY_LEFTCTRL), 0x5cu);
	EXPECT_EQ(map.HaikuCode(KEY_LEFTALT), 0x5du);
	EXPECT_EQ(map.HaikuCode(KEY_SPACE), 0x5eu);
	EXPECT_EQ(map.HaikuCode(KEY_F1), 0x02u);
	EXPECT_EQ(map.HaikuCode(KEY_RIGHTCTRL), 0x60u);
	EXPECT_EQ(map.HaikuCode(KEY_LEFTMETA), 0x66u);
	EXPECT_EQ(map.HaikuCode(KEY_SYSRQ), 0x0eu);
	EXPECT_EQ(map.HaikuCode(KEY_PAUSE), 0x10u);
}

TEST(KeyMap, BothShifts) {
	renku::KeyMap map;
	renku::KeyMap::Result left = map.Apply(KEY_LEFTSHIFT, 1);
	EXPECT_EQ(left.haikuKey, 0x4bu);
	EXPECT_NE(left.modifiers & renku::B_SHIFT_KEY, 0u);
	EXPECT_NE(left.modifiers & renku::B_LEFT_SHIFT_KEY, 0u);
	EXPECT_EQ(left.modifiers & renku::B_RIGHT_SHIFT_KEY, 0u);

	renku::KeyMap::Result right = map.Apply(KEY_RIGHTSHIFT, 1);
	EXPECT_EQ(right.haikuKey, 0x56u);
	EXPECT_NE(right.modifiers & renku::B_SHIFT_KEY, 0u);
	EXPECT_NE(right.modifiers & renku::B_LEFT_SHIFT_KEY, 0u);
	EXPECT_NE(right.modifiers & renku::B_RIGHT_SHIFT_KEY, 0u);

	renku::KeyMap::Result up = map.Apply(KEY_LEFTSHIFT, 0);
	EXPECT_NE(up.modifiers & renku::B_SHIFT_KEY, 0u);
	EXPECT_EQ(up.modifiers & renku::B_LEFT_SHIFT_KEY, 0u);
	EXPECT_NE(up.modifiers & renku::B_RIGHT_SHIFT_KEY, 0u);

	renku::KeyMap::Result none = map.Apply(KEY_RIGHTSHIFT, 0);
	EXPECT_EQ(none.modifiers & renku::B_SHIFT_KEY, 0u);
}

TEST(KeyMap, AltIsCommandMetaIsOption) {
	renku::KeyMap map;
	renku::KeyMap::Result alt = map.Apply(KEY_LEFTALT, 1);
	EXPECT_NE(alt.modifiers & renku::B_COMMAND_KEY, 0u);
	EXPECT_NE(alt.modifiers & renku::B_LEFT_COMMAND_KEY, 0u);
	EXPECT_EQ(alt.modifiers & renku::B_OPTION_KEY, 0u);

	renku::KeyMap::Result meta = map.Apply(KEY_LEFTMETA, 1);
	EXPECT_NE(meta.modifiers & renku::B_OPTION_KEY, 0u);
	EXPECT_NE(meta.modifiers & renku::B_LEFT_OPTION_KEY, 0u);
	EXPECT_EQ(meta.haikuKey, 0x66u);

	renku::KeyMap::Result ctrl = map.Apply(KEY_RIGHTCTRL, 1);
	EXPECT_NE(ctrl.modifiers & renku::B_CONTROL_KEY, 0u);
	EXPECT_NE(ctrl.modifiers & renku::B_RIGHT_CONTROL_KEY, 0u);
	EXPECT_EQ(ctrl.modifiers & renku::B_LEFT_CONTROL_KEY, 0u);
}

TEST(KeyMap, CapsLockIgnoresRepeat) {
	renku::KeyMap map;
	renku::KeyMap::Result down = map.Apply(KEY_CAPSLOCK, 1);
	EXPECT_EQ(down.haikuKey, 0x3bu);
	EXPECT_NE(down.modifiers & renku::B_CAPS_LOCK, 0u);
	EXPECT_TRUE(down.ledChanged);
	EXPECT_TRUE(map.TakeLedChanged());
	EXPECT_FALSE(map.TakeLedChanged());

	renku::KeyMap::Result repeat = map.Apply(KEY_CAPSLOCK, 2);
	EXPECT_NE(repeat.modifiers & renku::B_CAPS_LOCK, 0u);
	EXPECT_FALSE(repeat.ledChanged);

	renku::KeyMap::Result up = map.Apply(KEY_CAPSLOCK, 0);
	EXPECT_NE(up.modifiers & renku::B_CAPS_LOCK, 0u);

	renku::KeyMap::Result again = map.Apply(KEY_CAPSLOCK, 1);
	EXPECT_EQ(again.modifiers & renku::B_CAPS_LOCK, 0u);
	EXPECT_FALSE(map.CapsLock());
	EXPECT_TRUE(again.ledChanged);
}

TEST(KeyMap, AltRewritesPrintAndPause) {
	renku::KeyMap map;
	map.Apply(KEY_LEFTALT, 1);
	renku::KeyMap::Result print = map.Apply(KEY_SYSRQ, 1);
	EXPECT_EQ(print.haikuKey, 0x7eu);
	renku::KeyMap::Result pause = map.Apply(KEY_PAUSE, 1);
	EXPECT_EQ(pause.haikuKey, 0x7fu);
}
