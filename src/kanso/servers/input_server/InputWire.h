#pragma once

#include <kanso/input/InputProtocol.h>

#include <SupportDefs.h>

class BMessage;

// BMessage fields the input pipeline already uses, written as one wire event.
status_t kanso_input_event_from_message(const BMessage* message,
	kanso_input_event* out);
