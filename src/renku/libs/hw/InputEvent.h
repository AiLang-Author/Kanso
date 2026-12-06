#pragma once

#include <cstdint>

namespace renku {

// Button mask. Bit 0 is BTN_LEFT, bit 1 BTN_RIGHT, bit 2 BTN_MIDDLE.
constexpr uint32_t kButtonLeft = 1u << 0;
constexpr uint32_t kButtonRight = 1u << 1;
constexpr uint32_t kButtonMiddle = 1u << 2;

// Backend-neutral event. timeUs is CLOCK_MONOTONIC microseconds.
struct InputEvent {
	enum Type {
		KeyDown,
		KeyUp,
		MouseMove,
		MouseAbs,
		MouseButton,
		Wheel
	};

	Type type;
	uint64_t timeUs;
	uint32_t haikuKey;
	uint32_t modifiers;
	int32_t dx;
	int32_t dy;
	float absX;
	float absY;
	uint32_t buttons;
	int32_t wheelX;
	int32_t wheelY;
};

using InputCallback = void (*)(const InputEvent& event, void* user);

}  // namespace renku
