#include "EventAssembler.h"

#include <cstring>
#include <initializer_list>

#include <gtest/gtest.h>
#include <linux/input.h>

namespace {

input_event Ev(uint16_t type, uint16_t code, int32_t value, int sec = 1,
	int usec = 0) {
	input_event ev;
	memset(&ev, 0, sizeof(ev));
	ev.type = type;
	ev.code = code;
	ev.value = value;
	ev.time.tv_sec = sec;
	ev.time.tv_usec = usec;
	return ev;
}

void SetBit(uint8_t* bits, int bit) {
	bits[bit >> 3] = (uint8_t)(bits[bit >> 3] | (uint8_t)(1u << (bit & 7)));
}

}  // namespace

TEST(EventAssembler, KeyAndMoveFrame) {
	kanso::KeyMap map;
	kanso::EventAssembler asmblr;
	asmblr.SetKeyMap(&map);

	EXPECT_EQ(asmblr.Push(Ev(EV_KEY, KEY_A, 1, 2, 50)), kanso::EventAssembler::Pending);
	EXPECT_EQ(asmblr.Push(Ev(EV_REL, REL_X, 4, 2, 60)), kanso::EventAssembler::Pending);
	EXPECT_EQ(asmblr.Push(Ev(EV_REL, REL_Y, -3, 2, 70)), kanso::EventAssembler::Pending);
	EXPECT_EQ(asmblr.Push(Ev(EV_SYN, SYN_REPORT, 0, 2, 80)),
		kanso::EventAssembler::Frame);

	ASSERT_EQ(asmblr.FrameCount(), 2);
	EXPECT_EQ(asmblr.FrameAt(0).type, kanso::InputEvent::KeyDown);
	EXPECT_EQ(asmblr.FrameAt(0).kansoKey, 0x3cu);
	EXPECT_EQ(asmblr.FrameAt(0).timeUs, 2000050ull);
	EXPECT_EQ(asmblr.FrameAt(1).type, kanso::InputEvent::MouseMove);
	EXPECT_EQ(asmblr.FrameAt(1).dx, 4);
	EXPECT_EQ(asmblr.FrameAt(1).dy, -3);
	EXPECT_EQ(asmblr.FrameAt(1).timeUs, 2000070ull);
}

TEST(EventAssembler, SynDroppedDiscardsThenResync) {
	kanso::KeyMap map;
	kanso::EventAssembler asmblr;
	asmblr.SetKeyMap(&map);

	ASSERT_EQ(asmblr.Push(Ev(EV_KEY, KEY_A, 1)), kanso::EventAssembler::Pending);
	ASSERT_EQ(asmblr.Push(Ev(EV_SYN, SYN_REPORT, 0)), kanso::EventAssembler::Frame);
	ASSERT_EQ(asmblr.FrameAt(0).kansoKey, 0x3cu);

	// B is inside the dropped frame and must not be committed.
	ASSERT_EQ(asmblr.Push(Ev(EV_KEY, KEY_B, 1)), kanso::EventAssembler::Pending);
	ASSERT_EQ(asmblr.Push(Ev(EV_SYN, SYN_DROPPED, 0)), kanso::EventAssembler::Pending);
	ASSERT_EQ(asmblr.Push(Ev(EV_KEY, KEY_C, 1)), kanso::EventAssembler::Pending);
	EXPECT_EQ(asmblr.Push(Ev(EV_SYN, SYN_REPORT, 0)), kanso::EventAssembler::NeedResync);
	EXPECT_EQ(asmblr.FrameCount(), 0);
	EXPECT_EQ(map.KansoCode(KEY_B), 0x50u);

	uint8_t bits[96];
	memset(bits, 0, sizeof(bits));
	SetBit(bits, KEY_C);
	int n = asmblr.ApplyResync(bits, (int)sizeof(bits));
	ASSERT_EQ(n, 2);
	EXPECT_EQ(asmblr.FrameAt(0).type, kanso::InputEvent::KeyUp);
	EXPECT_EQ(asmblr.FrameAt(0).kansoKey, 0x3cu);
	EXPECT_EQ(asmblr.FrameAt(1).type, kanso::InputEvent::KeyDown);
	EXPECT_EQ(asmblr.FrameAt(1).kansoKey, 0x4eu);
}

TEST(EventAssembler, AbsScalesToScreen) {
	kanso::EventAssembler asmblr;
	asmblr.SetScreen(1920, 1080);
	asmblr.SetAbsRange(0, 0, 1000);
	asmblr.SetAbsRange(1, 0, 1000);
	ASSERT_EQ(asmblr.Push(Ev(EV_ABS, ABS_X, 1000)), kanso::EventAssembler::Pending);
	ASSERT_EQ(asmblr.Push(Ev(EV_ABS, ABS_Y, 0)), kanso::EventAssembler::Pending);
	ASSERT_EQ(asmblr.Push(Ev(EV_SYN, SYN_REPORT, 0)), kanso::EventAssembler::Frame);
	ASSERT_EQ(asmblr.FrameCount(), 1);
	EXPECT_EQ(asmblr.FrameAt(0).type, kanso::InputEvent::MouseAbs);
	EXPECT_FLOAT_EQ(asmblr.FrameAt(0).absX, 1919.f);
	EXPECT_FLOAT_EQ(asmblr.FrameAt(0).absY, 0.f);

	ASSERT_EQ(asmblr.Push(Ev(EV_ABS, ABS_X, 500)), kanso::EventAssembler::Pending);
	ASSERT_EQ(asmblr.Push(Ev(EV_ABS, ABS_Y, 500)), kanso::EventAssembler::Pending);
	ASSERT_EQ(asmblr.Push(Ev(EV_SYN, SYN_REPORT, 0)), kanso::EventAssembler::Frame);
	EXPECT_FLOAT_EQ(asmblr.FrameAt(0).absX, 959.5f);
	EXPECT_FLOAT_EQ(asmblr.FrameAt(0).absY, 539.5f);
}

bool Report(kanso::EventAssembler& asmblr, std::initializer_list<input_event> evs) {
	for (const input_event& ev : evs) {
		if (asmblr.Push(ev) != kanso::EventAssembler::Pending)
			return false;
	}
	return asmblr.Push(Ev(EV_SYN, SYN_REPORT, 0)) == kanso::EventAssembler::Frame;
}

TEST(EventAssembler, ButtonKeepsAbsolutePosition) {
	kanso::EventAssembler asmblr;
	asmblr.SetScreen(1280, 800);
	asmblr.SetAbsRange(0, 0, 32767);
	asmblr.SetAbsRange(1, 0, 32767);
	ASSERT_TRUE(Report(asmblr, {
		Ev(EV_ABS, ABS_X, 16384),
		Ev(EV_ABS, ABS_Y, 8192),
		Ev(EV_KEY, BTN_LEFT, 1),
	}));
	ASSERT_EQ(asmblr.FrameCount(), 2);
	const kanso::InputEvent* button = nullptr;
	for (int i = 0; i < asmblr.FrameCount(); i++) {
		if (asmblr.FrameAt(i).type == kanso::InputEvent::MouseButton)
			button = &asmblr.FrameAt(i);
	}
	ASSERT_NE(button, nullptr);
	EXPECT_NEAR(button->absX, 16384.f / 32767.f * 1279.f, 0.2f);
	EXPECT_NEAR(button->absY, 8192.f / 32767.f * 799.f, 0.2f);
	EXPECT_EQ(button->buttons, kanso::kButtonLeft);

	// A later click with no new sample stays where the pointer already is.
	ASSERT_TRUE(Report(asmblr, {Ev(EV_KEY, BTN_LEFT, 0)}));
	ASSERT_TRUE(Report(asmblr, {Ev(EV_KEY, BTN_LEFT, 1)}));
	EXPECT_EQ(asmblr.FrameAt(0).type, kanso::InputEvent::MouseButton);
	EXPECT_NEAR(asmblr.FrameAt(0).absX, 16384.f / 32767.f * 1279.f, 0.2f);
	EXPECT_NEAR(asmblr.FrameAt(0).absY, 8192.f / 32767.f * 799.f, 0.2f);
}

TEST(EventAssembler, WheelAndButton) {
	kanso::EventAssembler asmblr;
	ASSERT_EQ(asmblr.Push(Ev(EV_KEY, BTN_LEFT, 1)), kanso::EventAssembler::Pending);
	// Linux -1 is a turn toward the user. Kanso stores that as +1.
	ASSERT_EQ(asmblr.Push(Ev(EV_REL, REL_WHEEL, -1)), kanso::EventAssembler::Pending);
	ASSERT_EQ(asmblr.Push(Ev(EV_SYN, SYN_REPORT, 0)), kanso::EventAssembler::Frame);
	ASSERT_EQ(asmblr.FrameCount(), 2);
	EXPECT_EQ(asmblr.FrameAt(0).type, kanso::InputEvent::MouseButton);
	EXPECT_EQ(asmblr.FrameAt(0).buttons, kanso::kButtonLeft);
	EXPECT_EQ(asmblr.FrameAt(1).type, kanso::InputEvent::Wheel);
	EXPECT_FLOAT_EQ(asmblr.FrameAt(1).wheelY, 1.f);
	EXPECT_FLOAT_EQ(asmblr.FrameAt(1).wheelX, 0.f);
	EXPECT_EQ(asmblr.FrameAt(1).buttons, kanso::kButtonLeft);
}

TEST(EventAssembler, WheelUpIsNegative) {
	kanso::EventAssembler asmblr;
	ASSERT_TRUE(Report(asmblr, {Ev(EV_REL, REL_WHEEL, 1)}));
	ASSERT_EQ(asmblr.FrameCount(), 1);
	EXPECT_FLOAT_EQ(asmblr.FrameAt(0).wheelY, -1.f);
	EXPECT_FLOAT_EQ(asmblr.FrameAt(0).wheelX, 0.f);
}

TEST(EventAssembler, HorizontalWheelKeepsSign) {
	kanso::EventAssembler asmblr;
	ASSERT_TRUE(Report(asmblr, {Ev(EV_REL, REL_HWHEEL, 1)}));
	ASSERT_EQ(asmblr.FrameCount(), 1);
	EXPECT_FLOAT_EQ(asmblr.FrameAt(0).wheelX, 1.f);
	EXPECT_FLOAT_EQ(asmblr.FrameAt(0).wheelY, 0.f);
}

TEST(EventAssembler, HighResNotchIsNotDoubleCounted) {
	kanso::EventAssembler asmblr;
	// One physical notch: the kernel emits the legacy notch and 120
	// high-resolution units together. That is one Kanso notch, wheel-up.
	ASSERT_TRUE(Report(asmblr, {Ev(EV_REL, REL_WHEEL, 1), Ev(EV_REL, REL_WHEEL_HI_RES, 120)}));
	ASSERT_EQ(asmblr.FrameCount(), 1);
	EXPECT_FLOAT_EQ(asmblr.FrameAt(0).wheelY, -1.f);
}

TEST(EventAssembler, HighResFractionIsNotTruncated) {
	kanso::EventAssembler asmblr;
	// Half a notch, and no low-resolution event in the frame. Dropping
	// this or storing it in an int both come out as no scroll.
	ASSERT_TRUE(Report(asmblr, {Ev(EV_REL, REL_WHEEL_HI_RES, 60)}));
	ASSERT_EQ(asmblr.FrameCount(), 1);
	EXPECT_FLOAT_EQ(asmblr.FrameAt(0).wheelY, -0.5f);
}

TEST(EventAssembler, LowResWheelKeptWhenNoHighRes) {
	kanso::EventAssembler asmblr;
	ASSERT_TRUE(Report(asmblr, {Ev(EV_REL, REL_WHEEL, -1), Ev(EV_REL, REL_HWHEEL, 1)}));
	ASSERT_EQ(asmblr.FrameCount(), 1);
	EXPECT_FLOAT_EQ(asmblr.FrameAt(0).wheelY, 1.f);
	EXPECT_FLOAT_EQ(asmblr.FrameAt(0).wheelX, 1.f);
}

TEST(EventAssembler, HighResHorizontalNotch) {
	kanso::EventAssembler asmblr;
	ASSERT_TRUE(Report(asmblr, {Ev(EV_REL, REL_HWHEEL, 1), Ev(EV_REL, REL_HWHEEL_HI_RES, 120)}));
	ASSERT_EQ(asmblr.FrameCount(), 1);
	EXPECT_FLOAT_EQ(asmblr.FrameAt(0).wheelX, 1.f);
	EXPECT_FLOAT_EQ(asmblr.FrameAt(0).wheelY, 0.f);
}

TEST(EventAssembler, MtPositionUsedWhenNoAbsXY) {
	kanso::EventAssembler asmblr;
	asmblr.SetMtOnly(true);
	asmblr.SetScreen(100, 50);
	asmblr.SetAbsRange(0, 0, 10);
	asmblr.SetAbsRange(1, 0, 10);
	ASSERT_EQ(asmblr.Push(Ev(EV_ABS, ABS_MT_POSITION_X, 10)),
		kanso::EventAssembler::Pending);
	ASSERT_EQ(asmblr.Push(Ev(EV_ABS, ABS_MT_POSITION_Y, 10)),
		kanso::EventAssembler::Pending);
	ASSERT_EQ(asmblr.Push(Ev(EV_SYN, SYN_REPORT, 0)), kanso::EventAssembler::Frame);
	ASSERT_EQ(asmblr.FrameCount(), 1);
	EXPECT_FLOAT_EQ(asmblr.FrameAt(0).absX, 99.f);
	EXPECT_FLOAT_EQ(asmblr.FrameAt(0).absY, 49.f);
}
