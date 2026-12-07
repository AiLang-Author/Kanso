// Process-private futex waits. Deadlines use FUTEX_WAIT_BITSET with an
// absolute timespec on the deadline's clock (CLOCK_MONOTONIC by default,
// CLOCK_REALTIME when the deadline says so).
#ifndef RENKU_THREAD_FUTEX_H
#define RENKU_THREAD_FUTEX_H

#include "core/Timeout.h"

#include <linux/futex.h>
#include <pthread.h>
#include <sys/syscall.h>
#include <unistd.h>

#include <atomic>
#include <cerrno>
#include <cstdint>

namespace renku {

inline int
FutexWake(const void* addr, int count)
{
	return syscall(SYS_futex, addr, FUTEX_WAKE | FUTEX_PRIVATE_FLAG, count,
		nullptr, nullptr, 0);
}

inline int
FutexWaitValue(const void* addr, int32_t expected, const struct timespec* abs,
	clockid_t clock)
{
	int op = FUTEX_WAIT_BITSET | FUTEX_PRIVATE_FLAG;
	if (clock == CLOCK_REALTIME)
		op |= FUTEX_CLOCK_REALTIME;
	return syscall(SYS_futex, addr, op, expected, abs, nullptr,
		FUTEX_BITSET_MATCH_ANY);
}

// B_OK when *addr != expected (including a wake), B_TIMED_OUT, B_WOULD_BLOCK
// for a poll, B_INTERRUPTED when flags has B_CAN_INTERRUPT and a signal
// arrives. Without that flag an interrupt keeps waiting on the same deadline.
// pthread_testcancel() runs on EINTR so deferred pthread_cancel can land.
inline status_t
FutexWaitDeadline(std::atomic<int32_t>* addr, int32_t expected,
	const Deadline& deadline, uint32 flags)
{
	if (addr->load(std::memory_order_acquire) != expected)
		return B_OK;
	if (deadline.IsPoll())
		return B_WOULD_BLOCK;

	for (;;) {
		if (addr->load(std::memory_order_acquire) != expected)
			return B_OK;
		if (!deadline.IsInfinite() && deadline.Expired())
			return B_TIMED_OUT;

		const struct timespec* abs = nullptr;
		struct timespec ts;
		if (!deadline.IsInfinite()) {
			ts = deadline.AbsTimespec();
			abs = &ts;
		}
		int rc = FutexWaitValue(addr, expected, abs, deadline.clock);
		if (rc == 0)
			continue;
		if (errno == EAGAIN || errno == EWOULDBLOCK)
			continue;
		if (errno == ETIMEDOUT)
			return B_TIMED_OUT;
		if (errno == EINTR) {
			pthread_testcancel();
			if ((flags & B_CAN_INTERRUPT) != 0)
				return B_INTERRUPTED;
			continue;
		}
		return B_FROM_POSIX_ERROR(errno);
	}
}

inline status_t
FutexWaitForever(std::atomic<int32_t>* addr, int32_t expected)
{
	Deadline forever;
	return FutexWaitDeadline(addr, expected, forever, 0);
}

}  // namespace renku

#endif
