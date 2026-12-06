// Haiku (flags, timeout) -> absolute deadline. Every lane that blocks
// (snooze, semaphores, ports, wait_for_objects) uses this so they agree.
//
// Haiku rules implemented here:
//   no timeout flag, or timeout == B_INFINITE_TIMEOUT   -> wait forever
//   B_RELATIVE_TIMEOUT, timeout <= 0                    -> poll (caller returns
//                                                          B_WOULD_BLOCK)
//   B_RELATIVE_TIMEOUT, timeout > 0                     -> now + timeout (us)
//   B_ABSOLUTE_TIMEOUT                                  -> system_time() value
//   B_ABSOLUTE_REAL_TIME_TIMEOUT                        -> real_time_clock_usecs()
// A deadline already in the past is "expired": try once, then B_TIMED_OUT.
// system_time() is CLOCK_MONOTONIC in microseconds (see MonotonicMicros).
#ifndef RENKU_CORE_TIMEOUT_H
#define RENKU_CORE_TIMEOUT_H

#include <OS.h>

#include <cstdint>
#include <ctime>

namespace renku {

inline int64_t
ClockMicros(clockid_t clock)
{
	struct timespec ts;
	clock_gettime(clock, &ts);
	return int64_t(ts.tv_sec) * 1000000 + ts.tv_nsec / 1000;
}

inline int64_t MonotonicMicros() { return ClockMicros(CLOCK_MONOTONIC); }
inline int64_t RealtimeMicros() { return ClockMicros(CLOCK_REALTIME); }

struct Deadline {
	enum Kind { kInfinite, kPoll, kAt };

	Kind kind = kInfinite;
	clockid_t clock = CLOCK_MONOTONIC;
	int64_t atMicros = 0;		// absolute, on `clock`, when kind == kAt

	bool IsInfinite() const { return kind == kInfinite; }
	bool IsPoll() const { return kind == kPoll; }

	// For futex FUTEX_WAIT_BITSET, pthread_cond_clockwait, clock_nanosleep
	// with TIMER_ABSTIME. Only meaningful when kind == kAt.
	struct timespec AbsTimespec() const
	{
		struct timespec ts;
		int64_t t = atMicros < 0 ? 0 : atMicros;
		ts.tv_sec = time_t(t / 1000000);
		ts.tv_nsec = long((t % 1000000) * 1000);
		return ts;
	}

	int64_t RemainingMicros() const
	{
		if (kind == kInfinite)
			return INT64_MAX;
		if (kind == kPoll)
			return 0;
		int64_t left = atMicros - ClockMicros(clock);
		return left > 0 ? left : 0;
	}

	bool Expired() const { return kind != kInfinite && RemainingMicros() == 0; }

	// For poll/epoll_wait: -1 forever, 0 poll, else milliseconds rounded up
	// so we never wake before the deadline.
	int RemainingMillis() const
	{
		if (kind == kInfinite)
			return -1;
		int64_t us = RemainingMicros();
		int64_t ms = (us + 999) / 1000;
		return ms > INT32_MAX ? INT32_MAX : int(ms);
	}
};

// Relative timeouts longer than this are treated as infinite (avoids overflow
// in now + timeout; ~146 years).
constexpr int64_t kForeverMicros = int64_t(1) << 62;

inline Deadline
MakeDeadline(uint32 flags, bigtime_t timeout)
{
	Deadline d;
	if (timeout == B_INFINITE_TIMEOUT)
		return d;

	if ((flags & B_ABSOLUTE_TIMEOUT) != 0) {
		d.kind = Deadline::kAt;
		d.clock = (flags & B_TIMEOUT_REAL_TIME_BASE) != 0
			? CLOCK_REALTIME : CLOCK_MONOTONIC;
		d.atMicros = timeout;
		return d;
	}

	if ((flags & B_RELATIVE_TIMEOUT) != 0) {
		if (timeout <= 0) {
			d.kind = Deadline::kPoll;
			return d;
		}
		if (timeout >= kForeverMicros)
			return d;
		d.kind = Deadline::kAt;
		d.clock = CLOCK_MONOTONIC;
		d.atMicros = MonotonicMicros() + timeout;
		return d;
	}

	return d;
}

}  // namespace renku

#endif  // RENKU_CORE_TIMEOUT_H
