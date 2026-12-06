#pragma once

#include <cstdint>

namespace renku {

// Half-open pixel rectangle: [left, right) x [top, bottom).
struct Rect {
	int32_t left;
	int32_t top;
	int32_t right;
	int32_t bottom;
};

}  // namespace renku
