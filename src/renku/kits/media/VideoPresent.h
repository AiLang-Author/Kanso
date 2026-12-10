// Pixels do not fit in a connection ring. They live in a memfd pool.
// The ring carries one VideoDesc per frame. The caller owns the glass.
#ifndef RENKU_VIDEO_PRESENT_H
#define RENKU_VIDEO_PRESENT_H

#include "ConnectionRing.h"

#include <OS.h>

#include <stdint.h>

namespace renku {
namespace media {

enum { VIDEO_BGRA = 1 };

struct VideoDesc {
	int64_t		pts_us;		// media clock, microseconds
	uint32_t	width;
	uint32_t	height;
	uint32_t	stride;		// source row bytes
	uint32_t	format;		// VIDEO_BGRA
	uint32_t	slot;
};

struct VideoPool {
	int			memfd;
	void*		map;
	uint32_t	slots;
	uint32_t	slotBytes;	// height * width * 4
	uint32_t	width;
	uint32_t	height;
	uint32_t	stride;		// width * 4
};

// hasHeld starts false. held is a frame whose pts was still in the future
// when it was taken off the ring. It is not put back.
struct VideoPresent {
	ConnectionRing*	descs;
	VideoPool*		pool;
	VideoDesc		held;
	bool			hasHeld;
};

// slots, width, and height must be non-zero. A size that overflows size_t
// is B_BAD_VALUE. The mapping is MAP_SHARED on a memfd, not a shm name.
status_t video_pool_create(uint32_t slots, uint32_t width, uint32_t height,
	VideoPool* out);

void video_pool_close(VideoPool* pool);

uint8_t* video_pool_slot(VideoPool* pool, uint32_t slot);

// Copies BGRA into the next pool slot and publishes a VideoDesc on descs.
// width and height must match the pool. stride is the source row size and
// must be >= width * 4. B_WOULD_BLOCK when the descriptor ring is full.
// Does not open a device.
status_t video_publish(ConnectionRing* descs, VideoPool* pool, int64_t pts_us,
	const uint8_t* bgra, uint32_t width, uint32_t height, uint32_t stride);

// One clock tick. now_us is device-clock performance time. Holds one future
// frame. Of the frames with pts_us <= now_us, copies only the newest into
// dst, one row at a time, so destination padding stays put. dstStride must
// be >= width * 4. B_OK and *shown (when shown != nullptr) when a frame is
// shown. B_WOULD_BLOCK, and dst is left unchanged, when the next frame is
// still in the future or nothing is queued. Does not draw.
status_t video_present_frame(VideoPresent* present, int64_t now_us,
	uint8_t* dst, uint32_t dstStride, VideoDesc* shown);

}  // namespace media
}  // namespace renku

#endif
