#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif

#include "VideoPresent.h"

#include <errno.h>
#include <string.h>

#include <sys/mman.h>
#include <unistd.h>

#include <atomic>
#include <stddef.h>

namespace renku {
namespace media {

namespace {

// The connection ring page starts with these two indexes. The free pool
// slot is the write index modulo slots, while the ring is not full.
struct RingIndexes {
	std::atomic<uint32_t> write;
	std::atomic<uint32_t> read;
};

static_assert(sizeof(std::atomic<uint32_t>) == sizeof(uint32_t),
	"ring indexes share the page");
static_assert(offsetof(RingIndexes, write) == 0, "write index leads the page");
static_assert(offsetof(RingIndexes, read) == sizeof(uint32_t),
	"read index follows write");

status_t
copy_rows(uint8_t* dst, uint32_t dstStride, const uint8_t* src,
	uint32_t srcStride, uint32_t rowBytes, uint32_t height)
{
	if (dst == nullptr || src == nullptr || rowBytes == 0 || height == 0)
		return B_BAD_VALUE;
	if (dstStride < rowBytes || srcStride < rowBytes)
		return B_BAD_VALUE;
	if (height > 1) {
		uint32_t rows = height - 1;
		if (static_cast<size_t>(dstStride) > SIZE_MAX / rows
			|| static_cast<size_t>(srcStride) > SIZE_MAX / rows)
			return B_BAD_VALUE;
	}
	for (uint32_t y = 0; y < height; y++) {
		memcpy(dst + static_cast<size_t>(y) * dstStride,
			src + static_cast<size_t>(y) * srcStride,
			static_cast<size_t>(rowBytes));
	}
	return B_OK;
}

status_t
free_slot(ConnectionRing* descs, uint32_t* slot)
{
	if (descs->map == nullptr || descs->slots == 0)
		return B_BAD_VALUE;
	RingIndexes* indexes = static_cast<RingIndexes*>(descs->map);
	uint32_t write = indexes->write.load(std::memory_order_relaxed);
	uint32_t read = indexes->read.load(std::memory_order_acquire);
	if (write - read >= descs->slots)
		return B_WOULD_BLOCK;
	*slot = write % descs->slots;
	return B_OK;
}

status_t
check_desc(const VideoPool* pool, const VideoDesc& desc)
{
	if (desc.format != static_cast<uint32_t>(VIDEO_BGRA))
		return B_BAD_VALUE;
	if (desc.width != pool->width || desc.height != pool->height)
		return B_BAD_VALUE;
	if (desc.width > (UINT32_MAX / 4) || desc.slot >= pool->slots)
		return B_BAD_VALUE;
	if (desc.stride < desc.width * 4)
		return B_BAD_VALUE;
	return B_OK;
}

}  // namespace

status_t
video_pool_create(uint32_t slots, uint32_t width, uint32_t height, VideoPool* out)
{
	if (out == nullptr || slots == 0 || width == 0 || height == 0)
		return B_BAD_VALUE;
	if (width > (UINT32_MAX / 4))
		return B_BAD_VALUE;
	uint32_t stride = width * 4;
	if (height > (UINT32_MAX / stride))
		return B_BAD_VALUE;
	uint32_t slotBytes = height * stride;
	if (static_cast<size_t>(slotBytes) > (SIZE_MAX / slots))
		return B_BAD_VALUE;

	size_t bytes = static_cast<size_t>(slotBytes) * slots;
	int fd = memfd_create("renku-video", MFD_CLOEXEC);
	if (fd < 0)
		return B_FROM_POSIX_ERROR(errno);
	if (ftruncate(fd, static_cast<off_t>(bytes)) != 0) {
		status_t error = B_FROM_POSIX_ERROR(errno);
		::close(fd);
		return error;
	}
	void* mapped = mmap(nullptr, bytes, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
	if (mapped == MAP_FAILED) {
		status_t error = B_FROM_POSIX_ERROR(errno);
		::close(fd);
		return error;
	}

	out->memfd = fd;
	out->map = mapped;
	out->slots = slots;
	out->slotBytes = slotBytes;
	out->width = width;
	out->height = height;
	out->stride = stride;
	return B_OK;
}

void
video_pool_close(VideoPool* pool)
{
	if (pool == nullptr)
		return;
	if (pool->map != nullptr && pool->slots != 0 && pool->slotBytes != 0) {
		size_t bytes = static_cast<size_t>(pool->slotBytes) * pool->slots;
		munmap(pool->map, bytes);
	}
	if (pool->memfd >= 0)
		::close(pool->memfd);
	pool->memfd = -1;
	pool->map = nullptr;
	pool->slots = 0;
	pool->slotBytes = 0;
	pool->width = 0;
	pool->height = 0;
	pool->stride = 0;
}

uint8_t*
video_pool_slot(VideoPool* pool, uint32_t slot)
{
	if (pool == nullptr || pool->map == nullptr || pool->slots == 0
		|| slot >= pool->slots || pool->slotBytes == 0)
		return nullptr;
	return static_cast<uint8_t*>(pool->map)
		+ static_cast<size_t>(slot) * pool->slotBytes;
}

status_t
video_publish(ConnectionRing* descs, VideoPool* pool, int64_t pts_us,
	const uint8_t* bgra, uint32_t width, uint32_t height, uint32_t stride)
{
	if (descs == nullptr || pool == nullptr || pool->map == nullptr || bgra == nullptr)
		return B_BAD_VALUE;
	if (descs->slots != pool->slots || descs->stride < sizeof(VideoDesc))
		return B_BAD_VALUE;
	if (width != pool->width || height != pool->height || width == 0)
		return B_BAD_VALUE;
	if (pool->stride != width * 4 || stride < pool->stride)
		return B_BAD_VALUE;

	uint32_t slot = 0;
	status_t error = free_slot(descs, &slot);
	if (error != B_OK)
		return error;

	uint8_t* dst = video_pool_slot(pool, slot);
	error = copy_rows(dst, pool->stride, bgra, stride, pool->stride, height);
	if (error != B_OK)
		return error;

	VideoDesc desc = {};
	desc.pts_us = pts_us;
	desc.width = width;
	desc.height = height;
	desc.stride = stride;
	desc.format = static_cast<uint32_t>(VIDEO_BGRA);
	desc.slot = slot;
	return ring_publish(descs, &desc, sizeof(desc));
}

status_t
video_present_frame(VideoPresent* present, int64_t now_us, uint8_t* dst,
	uint32_t dstStride, VideoDesc* shown)
{
	if (present == nullptr || present->descs == nullptr || present->pool == nullptr
		|| dst == nullptr)
		return B_BAD_VALUE;

	VideoPool* pool = present->pool;
	ConnectionRing* descs = present->descs;
	if (pool->map == nullptr || descs->map == nullptr || pool->width == 0
		|| pool->height == 0 || pool->slots == 0)
		return B_BAD_VALUE;
	if (pool->width > (UINT32_MAX / 4))
		return B_BAD_VALUE;
	uint32_t rowBytes = pool->width * 4;
	if (pool->stride < rowBytes || dstStride < rowBytes)
		return B_BAD_VALUE;

	bool have = false;
	VideoDesc best = {};
	if (present->hasHeld) {
		if (present->held.pts_us > now_us)
			return B_WOULD_BLOCK;
		status_t error = check_desc(pool, present->held);
		if (error != B_OK) {
			present->hasHeld = false;
			return error;
		}
		best = present->held;
		have = true;
		present->hasHeld = false;
	}

	for (;;) {
		VideoDesc desc;
		size_t got = 0;
		status_t error = ring_consume(descs, &desc, sizeof(desc), &got, 0);
		if (error == B_WOULD_BLOCK)
			break;
		if (error != B_OK)
			return error;
		if (got != sizeof(desc))
			return B_BAD_DATA;
		if (desc.pts_us > now_us) {
			present->held = desc;
			present->hasHeld = true;
			break;
		}
		error = check_desc(pool, desc);
		if (error != B_OK)
			return error;
		if (!have || desc.pts_us >= best.pts_us)
			best = desc;
		have = true;
	}

	if (!have)
		return B_WOULD_BLOCK;

	const uint8_t* src = video_pool_slot(pool, best.slot);
	status_t error = copy_rows(dst, dstStride, src, pool->stride, rowBytes,
		pool->height);
	if (error != B_OK)
		return error;
	if (shown != nullptr)
		*shown = best;
	return B_OK;
}

}  // namespace media
}  // namespace renku
