#pragma once

#include <cstdint>

namespace renku {

inline bool TestBit(const uint8_t* bits, int len, int bit) {
	if (bit < 0 || bits == nullptr || len <= 0)
		return false;
	int byte = bit >> 3;
	if (byte >= len)
		return false;
	return (bits[byte] & (uint8_t)(1u << (bit & 7))) != 0;
}

inline void SetBit(uint8_t* bits, int bit, bool on) {
	int byte = bit >> 3;
	uint8_t mask = (uint8_t)(1u << (bit & 7));
	if (on)
		bits[byte] |= mask;
	else
		bits[byte] &= (uint8_t)~mask;
}

}  // namespace renku
