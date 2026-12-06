#pragma once

#include "KeyCodes.h"

#include <cstdint>

namespace renku {

// Linux KEY_* to Haiku raw key, plus modifier and lock state.
// Codes come from Haiku's evdev_to_haiku_keymap. HID usage-page encodings
// are stored as 0; they are not 8-bit raw keycodes.
class KeyMap {
public:
	struct Result {
		uint32_t haikuKey;
		uint32_t modifiers;
		bool ledChanged;
	};

	KeyMap();

	// Lookup only. Uses modifiers already held, so Alt+PrintScreen is SysRq.
	uint32_t HaikuCode(uint16_t linuxCode) const;

	// value is the evdev value: 0 up, 1 down, 2 repeat.
	// Lock keys toggle only on 1. Both shift keys set B_SHIFT_KEY.
	Result Apply(uint16_t linuxCode, int value);

	uint32_t Modifiers() const { return modifiers_; }
	bool CapsLock() const { return (locks_ & B_CAPS_LOCK) != 0; }
	bool NumLock() const { return (locks_ & B_NUM_LOCK) != 0; }
	bool ScrollLock() const { return (locks_ & B_SCROLL_LOCK) != 0; }

	// True once since the last call if a lock LED should be rewritten.
	bool TakeLedChanged();

	void Reset();

private:
	void Compose();

	uint32_t held_;
	uint32_t locks_;
	uint32_t modifiers_;
	bool ledChanged_;
};

}  // namespace renku
