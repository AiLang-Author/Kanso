#include <OS.h>

#include <cerrno>
#include <ctime>

#include "core/Timeout.h"

// Kanso's <time.h> sets CLOCK_MONOTONIC to 0 (B_SYSTEM_TIMEBASE) and
// CLOCK_REALTIME to -1. Linux numbers are the other way around; never pass
// a Kanso time base to clock_nanosleep.
namespace {

constexpr int kKansoClockRealtime = -1;

status_t
SleepUntil(const kanso::Deadline& deadline, bool interruptible)
{
	if (deadline.IsPoll())
		return B_OK;

	if (deadline.IsInfinite()) {
		// No deadline. Chunk the wait so a non-interruptible sleep can
		// resume after EINTR without inventing a new end time.
		const struct timespec step{3600, 0};
		for (;;) {
			int rc = ::clock_nanosleep(CLOCK_MONOTONIC, 0, &step, nullptr);
			if (rc == 0)
				continue;
			if (rc == EINTR) {
				if (interruptible)
					return B_INTERRUPTED;
				continue;
			}
			return B_FROM_POSIX_ERROR(rc);
		}
	}

	const struct timespec abs = deadline.AbsTimespec();
	for (;;) {
		int rc = ::clock_nanosleep(deadline.clock, TIMER_ABSTIME, &abs,
			nullptr);
		if (rc == 0)
			return B_OK;
		if (rc == EINTR) {
			if (interruptible)
				return B_INTERRUPTED;
			// Same absolute deadline, so the sleep does not stretch.
			continue;
		}
		return B_FROM_POSIX_ERROR(rc);
	}
}

}  // namespace

// Userland snooze() goes through _kern_snooze_etc, which ORs B_CAN_INTERRUPT.
// The libroot wrapper itself only passes B_RELATIVE_TIMEOUT; the interrupt
// bit is the syscall's. Match the behavior callers actually see.
extern "C" status_t
snooze(bigtime_t amount)
{
	return snooze_etc(amount, B_SYSTEM_TIMEBASE,
		B_RELATIVE_TIMEOUT | B_CAN_INTERRUPT);
}

extern "C" status_t
snooze_until(bigtime_t time, int timeBase)
{
	return snooze_etc(time, timeBase, B_ABSOLUTE_TIMEOUT | B_CAN_INTERRUPT);
}

extern "C" status_t
snooze_etc(bigtime_t amount, int timeBase, uint32 flags)
{
	if (timeBase == kKansoClockRealtime)
		flags |= B_TIMEOUT_REAL_TIME_BASE;
	else if (timeBase != B_SYSTEM_TIMEBASE)
		return B_NOT_SUPPORTED;

	// A relative wait is pinned to the monotonic clock so a wall-clock step
	// cannot stretch it (kernel _user_snooze_etc).
	if ((flags & B_RELATIVE_TIMEOUT) != 0)
		flags &= ~static_cast<uint32>(B_TIMEOUT_REAL_TIME_BASE);

	const kanso::Deadline deadline = kanso::MakeDeadline(flags, amount);
	// Completed snooze is B_OK, including a zero/negative relative amount
	// and an absolute deadline already in the past. B_TIMED_OUT is not used.
	return SleepUntil(deadline, (flags & B_CAN_INTERRUPT) != 0);
}

extern "C" bigtime_t
system_time(void)
{
	return kanso::MonotonicMicros();
}

extern "C" nanotime_t
system_time_nsecs(void)
{
	struct timespec ts;
	if (::clock_gettime(CLOCK_MONOTONIC, &ts) != 0)
		return 0;
	return static_cast<nanotime_t>(ts.tv_sec) * 1000000000
		+ static_cast<nanotime_t>(ts.tv_nsec);
}

extern "C" unsigned long
real_time_clock(void)
{
	return static_cast<unsigned long>(kanso::RealtimeMicros() / 1000000);
}

extern "C" bigtime_t
real_time_clock_usecs(void)
{
	return kanso::RealtimeMicros();
}

// Kanso's userland wrapper is void and drops the kernel status. EPERM from
// clock_settime therefore cannot be returned as B_PERMISSION_DENIED.
extern "C" void
set_real_time_clock(unsigned long secsSinceJan1st1970)
{
	struct timespec ts;
	ts.tv_sec = static_cast<time_t>(secsSinceJan1st1970);
	ts.tv_nsec = 0;
	(void)::clock_settime(CLOCK_REALTIME, &ts);
}
