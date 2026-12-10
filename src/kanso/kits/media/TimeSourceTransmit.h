// The one-page clock BTimeSource already reads. One writer, many readers.
// performance time is device frames. real time is CLOCK_MONOTONIC.
#ifndef KANSO_TIME_SOURCE_TRANSMIT_H
#define KANSO_TIME_SOURCE_TRANSMIT_H

#include <OS.h>

// Must be a multiple of the page size, and a power of two.
#define TS_AREA_SIZE	B_PAGE_SIZE
#define TS_INDEX_COUNT	128

namespace BPrivate {
namespace media {

struct TimeSourceTransmit {
	int32		readindex;
	int32		writeindex;
	int32		isrunning;
	bigtime_t	realtime[TS_INDEX_COUNT];
	bigtime_t	perftime[TS_INDEX_COUNT];
	float		drift[TS_INDEX_COUNT];
};

static_assert(sizeof(TimeSourceTransmit) <= TS_AREA_SIZE,
	"time source page spills");

inline status_t
transmit_publish(TimeSourceTransmit* buf, bigtime_t performance,
	bigtime_t real, float drift)
{
	if (buf == nullptr || !(drift > 0.0f))
		return B_BAD_VALUE;
	int32 index = atomic_add(&buf->writeindex, 1);
	index &= (TS_INDEX_COUNT - 1);
	buf->realtime[index] = real;
	buf->perftime[index] = performance;
	buf->drift[index] = drift;
	atomic_add(&buf->readindex, 1);
	return B_OK;
}

inline void
transmit_read(TimeSourceTransmit* buf, bigtime_t* performance,
	bigtime_t* real, float* drift)
{
	int32 index = atomic_or(&buf->readindex, 0);
	index &= (TS_INDEX_COUNT - 1);
	*real = buf->realtime[index];
	*performance = buf->perftime[index];
	*drift = buf->drift[index];
}

}  // namespace media
}  // namespace BPrivate

#endif
