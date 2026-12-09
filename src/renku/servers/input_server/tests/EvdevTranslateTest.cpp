#include "EvdevTranslate.h"

#include <AppDefs.h>

#include <string.h>

#include <gtest/gtest.h>

namespace {

int
shift_a(uint32_t key, uint32_t modifiers, char* bytes, int capacity,
	int32_t* rawChar, void* /*user*/)
{
	*rawChar = -1;
	if (key == 0x3c && (modifiers & 0x1u) != 0 && capacity > 0) {
		bytes[0] = 'A';
		*rawChar = 'A';
		return 1;
	}
	return 0;
}

const renku_input_event*
find_what(const renku_input_event* events, int count, uint32_t what)
{
	for (int i = 0; i < count; i++) {
		if (events[i].what == what)
			return &events[i];
	}
	return NULL;
}

class ScriptSource : public EvdevEventSource {
public:
	explicit ScriptSource(const renku::InputEvent& event)
		:
		fEvent(event)
	{
	}

	int Dispatch(renku::InputCallback callback, void* user) override
	{
		callback(fEvent, user);
		return 1;
	}

private:
	renku::InputEvent fEvent;
};

}  // namespace


TEST(SRV_Evdev, KeyWithModifiers)
{
	EvdevTranslator translator;
	translator.SetKeyChars(&shift_a, NULL);

	renku::InputEvent event = {};
	event.type = renku::InputEvent::KeyDown;
	event.timeUs = 1000;
	event.haikuKey = 0x3c;
	event.modifiers = 0x1u | 0x100u;

	renku_input_event out[2];
	int count = translator.Translate(event, out, 2);
	ASSERT_EQ(count, 2);

	const renku_input_event* changed = find_what(out, count, B_MODIFIERS_CHANGED);
	const renku_input_event* key = find_what(out, count, B_KEY_DOWN);
	ASSERT_NE(changed, nullptr);
	ASSERT_NE(key, nullptr);
	EXPECT_EQ(changed->old_modifiers, 0);
	EXPECT_EQ(changed->modifiers, event.modifiers);
	EXPECT_EQ(key->modifiers, event.modifiers);
	EXPECT_EQ(key->key, 0x3cu);
	EXPECT_EQ(key->raw_char, (int32_t)'A');
	EXPECT_EQ(key->bytes_len, 1);
	EXPECT_EQ(key->bytes[0], 'A');
	EXPECT_EQ(key->key_repeat, 0);
	EXPECT_NE(key->states[0x3c >> 3] & (1u << (0x3c & 7)), 0u);

	count = translator.Translate(event, out, 2);
	key = find_what(out, count, B_KEY_DOWN);
	ASSERT_NE(key, nullptr);
	EXPECT_EQ(key->key_repeat, 2);
}


TEST(SRV_Evdev, MouseMoveButtonsAndWheel)
{
	EvdevTranslator translator;
	renku::InputEvent move = {};
	move.type = renku::InputEvent::MouseMove;
	move.timeUs = 50;
	move.dx = 3;
	move.dy = 4;
	move.absX = 10;
	move.absY = 20;
	move.buttons = renku::kButtonLeft;

	renku_input_event out[2];
	int count = translator.Translate(move, out, 2);
	ASSERT_EQ(count, 1);
	EXPECT_EQ(out[0].what, (uint32_t)B_MOUSE_MOVED);
	EXPECT_EQ(out[0].delta_x, 3);
	EXPECT_EQ(out[0].delta_y, 4);
	EXPECT_FLOAT_EQ(out[0].where_x, 10.f);
	EXPECT_FLOAT_EQ(out[0].where_y, 20.f);
	EXPECT_EQ(out[0].buttons, (int32_t)renku::kButtonLeft);

	renku::InputEvent down = {};
	down.type = renku::InputEvent::MouseButton;
	down.timeUs = 1000;
	down.absX = 10;
	down.absY = 20;
	down.buttons = renku::kButtonLeft;
	count = translator.Translate(down, out, 2);
	ASSERT_EQ(count, 1);
	EXPECT_EQ(out[0].what, (uint32_t)B_MOUSE_DOWN);
	EXPECT_EQ(out[0].clicks, 1);

	renku::InputEvent up = down;
	up.buttons = 0;
	up.timeUs = 2000;
	count = translator.Translate(up, out, 2);
	ASSERT_EQ(count, 1);
	EXPECT_EQ(out[0].what, (uint32_t)B_MOUSE_UP);

	down.timeUs = 1000 + 100000;
	count = translator.Translate(down, out, 2);
	ASSERT_EQ(count, 1);
	EXPECT_EQ(out[0].what, (uint32_t)B_MOUSE_DOWN);
	EXPECT_EQ(out[0].clicks, 2);
	EXPECT_FLOAT_EQ(out[0].where_y, 20.f);

	renku::InputEvent wheel = {};
	wheel.type = renku::InputEvent::Wheel;
	wheel.timeUs = 2000;
	// Already Haiku's sign: wheel-up is negative. The translator must not
	// flip it again, and a fraction must not become 0 on the wire.
	wheel.wheelX = 0.25f;
	wheel.wheelY = -0.5f;
	count = translator.Translate(wheel, out, 2);
	ASSERT_EQ(count, 1);
	EXPECT_EQ(out[0].what, (uint32_t)B_MOUSE_WHEEL_CHANGED);
	EXPECT_FLOAT_EQ(out[0].wheel_x, 0.25f);
	EXPECT_FLOAT_EQ(out[0].wheel_y, -0.5f);
	EXPECT_FLOAT_EQ(out[0].where_x, 10.f);
	EXPECT_FLOAT_EQ(out[0].where_y, 20.f);

	wheel.wheelX = 1.f;
	wheel.wheelY = -1.f;
	count = translator.Translate(wheel, out, 2);
	ASSERT_EQ(count, 1);
	EXPECT_FLOAT_EQ(out[0].wheel_x, 1.f);
	EXPECT_FLOAT_EQ(out[0].wheel_y, -1.f);
}


TEST(SRV_Evdev, DrainFakeSource)
{
	EvdevTranslator translator;
	translator.SetKeyChars(&shift_a, NULL);
	renku::InputEvent event = {};
	event.type = renku::InputEvent::KeyDown;
	event.haikuKey = 0x3c;
	event.modifiers = 0x1u;
	event.timeUs = 5;
	ScriptSource source(event);

	renku_input_event out[4];
	int count = translator.Drain(&source, out, 4);
	ASSERT_GE(count, 1);
	EXPECT_NE(find_what(out, count, B_KEY_DOWN), nullptr);
}
