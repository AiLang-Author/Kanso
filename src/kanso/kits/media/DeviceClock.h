// Master clock for one output. performance time is frames the device has
// consumed, in microseconds. real time is CLOCK_MONOTONIC. One publish
// per period. The page is the TimeSourceTransmit BTimeSource reads.
#ifndef KANSO_DEVICE_CLOCK_H
#define KANSO_DEVICE_CLOCK_H

#include <OS.h>

namespace kanso {
namespace media {

struct DeviceClock {
	int		memfd;
	void*	map;
};

status_t clock_create(DeviceClock* out);

// frames is the device position. A position that did not move, or a
// real time that did not move, is B_BAD_VALUE and the page stays put.
status_t clock_publish(DeviceClock* clock, uint32_t frames, uint32_t rate);

status_t clock_read(DeviceClock* clock, bigtime_t* performance,
	bigtime_t* real, float* drift);

void clock_close(DeviceClock* clock);

}  // namespace media
}  // namespace kanso

#endif
