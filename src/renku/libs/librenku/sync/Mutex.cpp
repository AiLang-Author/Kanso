// Port of Haiku libroot locks/mutex.cpp. The int32 lock word keeps
// B_USER_MUTEX_LOCKED / _WAITING / _DISABLED. Uncontended lock and unlock
// are atomic and do not enter the kernel; a contended lock waits on the
// same word with a private futex.
#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif

#include "thread/Futex.h"

#include <locks.h>

#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <cstdio>
#include <cstdlib>

constexpr int32 kLocked = 0x01;
constexpr int32 kWaiting = 0x02;
constexpr int32 kDisabled = 0x04;
constexpr uint32 kMaxSpins = 100;

static int
CpuCount()
{
	static int count = 0;
	if (count == 0) {
		long n = sysconf(_SC_NPROCESSORS_ONLN);
		count = n < 1 ? 1 : static_cast<int>(n);
	}
	return count;
}

void
__mutex_init(mutex* lock, const char* name)
{
	__mutex_init_etc(lock, name, 0);
}

void
__mutex_init_etc(mutex* lock, const char* name, uint32 flags)
{
	if ((flags & MUTEX_FLAG_CLONE_NAME) != 0 && name != nullptr)
		lock->name = strdup(name);
	else
		lock->name = name;
	lock->lock = 0;
	lock->flags = flags;
	if (CpuCount() < 2)
		lock->flags &= ~uint32(MUTEX_FLAG_ADAPTIVE);
}

void
__mutex_destroy(mutex* lock)
{
	if (lock == nullptr)
		return;
	if ((lock->flags & MUTEX_FLAG_CLONE_NAME) != 0)
		free(const_cast<char*>(lock->name));
	lock->name = nullptr;
	lock->lock = 0;
}

status_t
__mutex_lock(mutex* lock)
{
	const uint32 spins = (lock->flags & MUTEX_FLAG_ADAPTIVE) != 0
		? kMaxSpins : 1;

	uint32 count = 0;
	int32 old;
	do {
		old = atomic_test_and_set(&lock->lock, kLocked, 0);
		if (old == 0 || (old & kDisabled) != 0)
			return B_OK;
	} while (count++ < spins && (old & kWaiting) != 0);

	for (;;) {
		old = atomic_or(&lock->lock, kLocked | kWaiting);
		if ((old & kDisabled) != 0)
			return B_OK;
		if ((old & kLocked) == 0)
			return B_OK;

		const int32 expect = old | kLocked | kWaiting;
		for (;;) {
			if (atomic_get(&lock->lock) != expect)
				break;
			int rc = renku::FutexWaitValue(&lock->lock, expect, nullptr,
				CLOCK_MONOTONIC);
			if (rc == 0 || errno == EAGAIN || errno == EWOULDBLOCK
				|| errno == EINTR) {
				break;
			}
			return B_FROM_POSIX_ERROR(errno);
		}
	}
}

void
__mutex_unlock(mutex* lock)
{
	int32 old = atomic_and(&lock->lock, ~kLocked);
	if ((old & kLocked) == 0) {
		fprintf(stderr, "librenku: mutex unlocked when not locked\n");
		abort();
	}
	if ((old & kWaiting) != 0 && (old & kDisabled) == 0)
		renku::FutexWake(&lock->lock, 1);
}
