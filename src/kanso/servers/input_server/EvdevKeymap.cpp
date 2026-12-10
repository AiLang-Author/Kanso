#include "EvdevKeymap.h"

#include "UsKeymap.h"

#include <DataIO.h>

#include <string.h>


status_t
EvdevKeymapLoad(KeymapState* state)
{
	if (state == NULL)
		return B_BAD_VALUE;
	state->activeDead = 0;
	BMemoryIO stream(kUsInternationalKeymap, kUsInternationalKeymapSize);
	return state->map.SetTo(stream);
}


int
EvdevKeymapHook(uint32_t key, uint32_t modifiers, char* bytes, int capacity,
	int32_t* rawChar, void* user)
{
	if (rawChar != NULL)
		*rawChar = -1;
	KeymapState* state = static_cast<KeymapState*>(user);
	if (state == NULL || bytes == NULL || capacity <= 0)
		return 0;

	uint8 newDead = 0;
	if (state->activeDead == 0)
		newDead = state->map.ActiveDeadKey(key, modifiers);

	char* text = NULL;
	int32 length = 0;
	if (newDead == 0) {
		state->map.GetChars(key, modifiers, state->activeDead, &text, &length);
	}

	char* rawText = NULL;
	int32 rawLength = 0;
	state->map.GetChars(key, 0, 0, &rawText, &rawLength);
	if (rawChar != NULL && rawLength > 0 && rawText != NULL)
		*rawChar = (int32_t)(uint8_t)rawText[0];

	int copied = 0;
	if (text != NULL && length > 0) {
		copied = length;
		if (copied > capacity)
			copied = capacity;
		memcpy(bytes, text, (size_t)copied);
	}

	if (newDead == 0)
		state->activeDead = 0;
	else
		state->activeDead = newDead;

	delete[] text;
	delete[] rawText;
	return copied;
}
