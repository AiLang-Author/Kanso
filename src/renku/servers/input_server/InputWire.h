#pragma once

#include <renku/input/InputProtocol.h>

#include <SupportDefs.h>

class BMessage;

// BMessage fields the input pipeline already uses, written as one wire event.
status_t renku_input_event_from_message(const BMessage* message,
	renku_input_event* out);
