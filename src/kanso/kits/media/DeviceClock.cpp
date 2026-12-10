#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif

#include "DeviceClock.h"

#include "TimeSourceTransmit.h"

#include <errno.h>
#include <string.h>
#include <time.h>

#include <sys/mman.h>
#include <unistd.h>

namespace kanso {
namespace media {

namespace {

bigtime_t
monotonic_us()
{
	timespec now;
	clock_gettime(CLOCK_MONOTONIC, &now);
	return static_cast<bigtime_t>(now.tv_sec) * 1000000
		+ now.tv_nsec / 1000;
}

BPrivate::media::TimeSourceTransmit*
page_of(DeviceClock* clock)
{
	return static_cast<BPrivate::media::TimeSourceTransmit*>(clock->map);
}

}  // namespace

status_t
clock_create(DeviceClock* out)
{
	if (out == nullptr)
		return B_BAD_VALUE;
	out->memfd = -1;
	out->map = nullptr;

	int fd = memfd_create("kanso-timesource", MFD_CLOEXEC);
	if (fd < 0)
		return B_FROM_POSIX_ERROR(errno);
	if (ftruncate(fd, TS_AREA_SIZE) != 0) {
		status_t error = B_FROM_POSIX_ERROR(errno);
		::close(fd);
		return error;
	}
	void* mapped = mmap(nullptr, TS_AREA_SIZE, PROT_READ | PROT_WRITE,
		MAP_SHARED, fd, 0);
	if (mapped == MAP_FAILED) {
		status_t error = B_FROM_POSIX_ERROR(errno);
		::close(fd);
		return error;
	}

	bigtime_t now = monotonic_us();
	BPrivate::media::TimeSourceTransmit* buf
		= static_cast<BPrivate::media::TimeSourceTransmit*>(mapped);
	memset(buf, 0, sizeof(*buf));
	buf->readindex = 0;
	buf->writeindex = 1;
	buf->isrunning = 1;
	buf->realtime[0] = now;
	buf->perftime[0] = 0;
	buf->drift[0] = 1.0f;

	out->memfd = fd;
	out->map = mapped;
	return B_OK;
}

status_t
clock_publish(DeviceClock* clock, uint32_t frames, uint32_t rate)
{
	if (clock == nullptr || clock->map == nullptr || rate == 0)
		return B_BAD_VALUE;

	bigtime_t performance = static_cast<bigtime_t>(frames) * 1000000 / rate;
	bigtime_t real = monotonic_us();
	bigtime_t lastPerformance = 0;
	bigtime_t lastReal = 0;
	float lastDrift = 0;
	BPrivate::media::transmit_read(page_of(clock), &lastPerformance, &lastReal,
		&lastDrift);
	if (performance <= lastPerformance || real <= lastReal)
		return B_BAD_VALUE;
	float drift = static_cast<float>(performance - lastPerformance)
		/ static_cast<float>(real - lastReal);
	return BPrivate::media::transmit_publish(page_of(clock), performance, real,
		drift);
}

status_t
clock_read(DeviceClock* clock, bigtime_t* performance, bigtime_t* real,
	float* drift)
{
	if (clock == nullptr || clock->map == nullptr || performance == nullptr
		|| real == nullptr || drift == nullptr)
		return B_BAD_VALUE;
	BPrivate::media::transmit_read(page_of(clock), performance, real, drift);
	return B_OK;
}

void
clock_close(DeviceClock* clock)
{
	if (clock == nullptr)
		return;
	if (clock->map != nullptr)
		munmap(clock->map, TS_AREA_SIZE);
	if (clock->memfd >= 0)
		::close(clock->memfd);
	clock->map = nullptr;
	clock->memfd = -1;
}

}  // namespace media
}  // namespace kanso
