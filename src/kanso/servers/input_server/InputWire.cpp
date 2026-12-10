#include "InputWire.h"

#include <Message.h>
#include <TypeConstants.h>

#include <string.h>


status_t
kanso_input_event_from_message(const BMessage* message, kanso_input_event* out)
{
	if (message == NULL || out == NULL)
		return B_BAD_VALUE;

	memset(out, 0, sizeof(*out));
	out->raw_char = -1;
	out->what = message->what;

	int64 when = 0;
	if (message->FindInt64("when", &when) == B_OK)
		out->when_us = when;

	int32 modifiers = 0;
	if (message->FindInt32("modifiers", &modifiers) == B_OK)
		out->modifiers = (uint32_t)modifiers;

	int32 oldModifiers = 0;
	if (message->FindInt32("be:old_modifiers", &oldModifiers) == B_OK)
		out->old_modifiers = oldModifiers;

	int32 key = 0;
	if (message->FindInt32("key", &key) == B_OK)
		out->key = (uint32_t)key;

	int32 raw = 0;
	if (message->FindInt32("raw_char", &raw) == B_OK)
		out->raw_char = raw;

	int32 repeat = 0;
	if (message->FindInt32("be:key_repeat", &repeat) == B_OK)
		out->key_repeat = repeat;

	int32 buttons = 0;
	if (message->FindInt32("buttons", &buttons) == B_OK)
		out->buttons = buttons;

	int32 clicks = 0;
	if (message->FindInt32("clicks", &clicks) == B_OK)
		out->clicks = clicks;

	int32 deltaX = 0;
	int32 deltaY = 0;
	if (message->FindInt32("be:delta_x", &deltaX) == B_OK)
		out->delta_x = deltaX;
	if (message->FindInt32("be:delta_y", &deltaY) == B_OK)
		out->delta_y = deltaY;

	BPoint where;
	if (message->FindPoint("where", &where) == B_OK) {
		out->where_x = where.x;
		out->where_y = where.y;
	}

	float wheelX = 0;
	float wheelY = 0;
	if (message->FindFloat("be:wheel_delta_x", &wheelX) == B_OK)
		out->wheel_x = wheelX;
	if (message->FindFloat("be:wheel_delta_y", &wheelY) == B_OK)
		out->wheel_y = wheelY;

	const void* bytes = NULL;
	ssize_t size = 0;
	if (message->FindData("bytes", B_STRING_TYPE, &bytes, &size) == B_OK
		&& bytes != NULL && size > 1) {
		int length = (int)size - 1;
		if (length > (int)sizeof(out->bytes))
			length = (int)sizeof(out->bytes);
		if (length < 0)
			length = 0;
		out->bytes_len = (uint8_t)length;
		memcpy(out->bytes, bytes, (size_t)length);
	} else {
		int length = 0;
		for (int32 index = 0; length < (int)sizeof(out->bytes); index++) {
			int8 byte = 0;
			if (message->FindInt8("byte", index, &byte) != B_OK)
				break;
			out->bytes[length++] = (uint8_t)byte;
		}
		out->bytes_len = (uint8_t)length;
	}

	const void* states = NULL;
	ssize_t statesSize = 0;
	if (message->FindData("states", B_UINT8_TYPE, &states, &statesSize) == B_OK
		&& states != NULL && statesSize > 0) {
		size_t copy = (size_t)statesSize;
		if (copy > sizeof(out->states))
			copy = sizeof(out->states);
		memcpy(out->states, states, copy);
	}
	return B_OK;
}
