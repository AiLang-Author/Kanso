#include "MixPeriod.h"

#include <string.h>

namespace renku {
namespace media {

namespace {

constexpr size_t kMaxSlot = 4096;

int16_t
sat16(int32_t sample)
{
	if (sample > 32767)
		return 32767;
	if (sample < -32768)
		return -32768;
	return static_cast<int16_t>(sample);
}

}  // namespace

void
mix_add(int16_t* dst, const int16_t* src, uint32_t samples, uint32_t gain)
{
	if (dst == nullptr || src == nullptr || samples == 0 || gain == 0)
		return;
	for (uint32_t i = 0; i < samples; i++) {
		int64_t scaled = (static_cast<int64_t>(src[i]) * gain) >> 16;
		dst[i] = sat16(static_cast<int32_t>(dst[i]) + static_cast<int32_t>(scaled));
	}
}

status_t
mix_period(ConnectionRing** rings, const uint32_t* gains, uint32_t count,
	int16_t* dst, uint32_t frames, uint32_t channels)
{
	if (dst == nullptr || frames == 0 || channels == 0)
		return B_BAD_VALUE;
	if (count > 0 && (rings == nullptr || gains == nullptr))
		return B_BAD_VALUE;

	uint64_t samples64 = static_cast<uint64_t>(frames) * channels;
	if (samples64 > UINT32_MAX)
		return B_BAD_VALUE;
	uint32_t samples = static_cast<uint32_t>(samples64);
	size_t need = static_cast<size_t>(samples) * sizeof(int16_t);
	if (need > kMaxSlot)
		return B_BAD_VALUE;

	memset(dst, 0, need);
	uint8_t scratch[kMaxSlot];
	for (uint32_t i = 0; i < count; i++) {
		if (rings[i] == nullptr)
			return B_BAD_VALUE;
		size_t got = 0;
		status_t error = ring_consume(rings[i], scratch, sizeof(scratch), &got, 0);
		if (error == B_WOULD_BLOCK)
			continue;
		if (error != B_OK)
			return error;
		if (got != need)
			return B_BAD_DATA;
		mix_add(dst, reinterpret_cast<int16_t*>(scratch), samples, gains[i]);
	}
	return B_OK;
}

}  // namespace media
}  // namespace renku
