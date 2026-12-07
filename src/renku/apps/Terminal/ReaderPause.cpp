#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif

#include "ReaderPause.h"

#include <errno.h>
#include <stdint.h>
#include <unistd.h>

#include <linux/futex.h>
#include <sys/eventfd.h>
#include <sys/syscall.h>


static const uint32_t kPaused = 1u;
static const uint32_t kQuit = 2u;


static void
FutexWait(uint32_t* addr, uint32_t expected)
{
	syscall(SYS_futex, addr, FUTEX_WAIT | FUTEX_PRIVATE_FLAG, expected,
		nullptr, nullptr, 0);
}


static void
FutexWake(uint32_t* addr)
{
	syscall(SYS_futex, addr, FUTEX_WAKE | FUTEX_PRIVATE_FLAG, INT32_MAX,
		nullptr, nullptr, 0);
}


ReaderPause::ReaderPause()
	:
	fState(0),
	fWakeFd(eventfd(0, EFD_CLOEXEC | EFD_NONBLOCK))
{
}


ReaderPause::~ReaderPause()
{
	if (fWakeFd >= 0)
		close(fWakeFd);
}


void
ReaderPause::_WakeWaiters()
{
	if (fWakeFd >= 0) {
		uint64_t one = 1;
		// Already-pending wake is enough; EAGAIN means the counter is full.
		if (write(fWakeFd, &one, sizeof(one)) < 0 && errno != EAGAIN
			&& errno != EINTR) {
			// The futex wake below still releases WaitWhilePaused.
		}
	}
	FutexWake(&fState);
}


void
ReaderPause::Pause()
{
	__atomic_fetch_or(&fState, kPaused, __ATOMIC_ACQ_REL);
	_WakeWaiters();
}


void
ReaderPause::Resume()
{
	__atomic_fetch_and(&fState, ~kPaused, __ATOMIC_ACQ_REL);
	FutexWake(&fState);
}


void
ReaderPause::RequestQuit()
{
	__atomic_fetch_or(&fState, kQuit, __ATOMIC_ACQ_REL);
	__atomic_fetch_and(&fState, ~kPaused, __ATOMIC_ACQ_REL);
	_WakeWaiters();
}


bool
ReaderPause::WaitWhilePaused()
{
	for (;;) {
		uint32_t state = __atomic_load_n(&fState, __ATOMIC_ACQUIRE);
		if ((state & kQuit) != 0)
			return false;
		if ((state & kPaused) == 0)
			return true;
		FutexWait(&fState, state);
	}
}


bool
ReaderPause::IsPaused() const
{
	uint32_t state = __atomic_load_n(&fState, __ATOMIC_ACQUIRE);
	return (state & kPaused) != 0 && (state & kQuit) == 0;
}


bool
ReaderPause::Quitting() const
{
	uint32_t state = __atomic_load_n(&fState, __ATOMIC_ACQUIRE);
	return (state & kQuit) != 0;
}


void
ReaderPause::DrainWake()
{
	if (fWakeFd < 0)
		return;
	uint64_t value;
	while (read(fWakeFd, &value, sizeof(value)) < 0 && errno == EINTR)
		;
}
