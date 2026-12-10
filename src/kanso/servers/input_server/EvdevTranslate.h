#pragma once

#include "InputEvent.h"

#include <kanso/input/InputProtocol.h>

// Turns kanso_hw InputEvents into the wire events in INPUT_PROTOCOL.md.
// A key-char hook supplies keymap output. The test installs a fake hook;
// the device installs BKeymap.

typedef int (*EvdevKeyChars)(uint32_t key, uint32_t modifiers, char* bytes,
	int capacity, int32_t* rawChar, void* user);

class EvdevEventSource {
public:
	virtual						~EvdevEventSource() {}
	virtual int					Dispatch(kanso::InputCallback callback,
									void* user) = 0;
};

class EvdevTranslator {
public:
								EvdevTranslator();

			void				SetKeyChars(EvdevKeyChars hook, void* user);
			int					Translate(const kanso::InputEvent& event,
									kanso_input_event* out, int capacity);
			int					Drain(EvdevEventSource* source,
									kanso_input_event* out, int capacity);

private:
			void				SetStates(kanso_input_event* event) const;
			void				SetKeyBit(uint32_t key, bool down);
			int					EmitKey(const kanso::InputEvent& event,
									bool down, kanso_input_event* out,
									int capacity);
			int					EmitMouse(const kanso::InputEvent& event,
									uint32_t what, kanso_input_event* out,
									int capacity);

			EvdevKeyChars		fKeyChars;
			void*				fKeyCharsUser;
			uint32_t			fModifiers;
			uint32_t			fButtons;
			uint8_t				fStates[16];
			uint32_t			fLastKey;
			int32_t				fRepeat;
			bool				fLastWasDown;
			int64_t				fClickTime;
			float				fClickX;
			float				fClickY;
			uint32_t			fClickButtons;
			int32_t				fClickCount;
			float				fWhereX;
			float				fWhereY;
};
