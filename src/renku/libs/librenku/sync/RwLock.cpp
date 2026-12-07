// Port of Haiku libroot locks/rw_lock.cpp. Waiters block on a private futex
// word instead of _kern_block_thread. The public rw_lock layout is unchanged.
#include "thread/Futex.h"

#include <locks.h>

#include <stdio.h>
#include <stdlib.h>

// Completes the incomplete struct from locks.h (extern "C").
struct rw_lock_waiter {
	rw_lock_waiter* next;
	thread_id thread;
	bool writer;
	std::atomic<int32_t> gate;
	status_t wakeStatus;
};

static void
WakeWaiter(rw_lock_waiter* waiter, status_t status)
{
	waiter->wakeStatus = status;
	waiter->gate.store(1, std::memory_order_release);
	renku::FutexWake(&waiter->gate, 1);
}

static status_t
rw_lock_wait(rw_lock* lock, bool writer)
{
	rw_lock_waiter waiter;
	waiter.thread = find_thread(nullptr);
	waiter.next = nullptr;
	waiter.writer = writer;
	waiter.gate.store(0, std::memory_order_relaxed);
	waiter.wakeStatus = B_OK;

	if (lock->waiters != nullptr)
		lock->last_waiter->next = &waiter;
	else
		lock->waiters = &waiter;
	lock->last_waiter = &waiter;

	__mutex_unlock(&lock->lock);
	while (waiter.gate.load(std::memory_order_acquire) == 0)
		renku::FutexWaitForever(&waiter.gate, 0);
	// Always return with the mutex held so callers can drop it. Looping
	// covers the rare unexpected futex error from __mutex_lock.
	while (__mutex_lock(&lock->lock) != B_OK) {
	}
	return waiter.wakeStatus;
}

static void
rw_lock_unblock(rw_lock* lock)
{
	if (lock->holder >= 0)
		return;

	rw_lock_waiter* waiter = lock->waiters;
	if (waiter == nullptr)
		return;

	if (waiter->writer) {
		if (lock->reader_count > 0)
			return;
		lock->waiters = waiter->next;
		if (lock->waiters == nullptr)
			lock->last_waiter = nullptr;
		lock->holder = waiter->thread;
		WakeWaiter(waiter, B_OK);
		return;
	}

	while (waiter != nullptr && !waiter->writer) {
		lock->reader_count++;
		lock->waiters = waiter->next;
		if (lock->waiters == nullptr)
			lock->last_waiter = nullptr;
		WakeWaiter(waiter, B_OK);
		waiter = lock->waiters;
	}
}

void
__rw_lock_init(rw_lock* lock, const char* name)
{
	__rw_lock_init_etc(lock, name, 0);
}

void
__rw_lock_init_etc(rw_lock* lock, const char* name, uint32 flags)
{
	lock->waiters = nullptr;
	lock->last_waiter = nullptr;
	lock->holder = -1;
	lock->reader_count = 0;
	lock->writer_count = 0;
	lock->owner_count = 0;
	__mutex_init_etc(&lock->lock, name, flags);
}

void
__rw_lock_destroy(rw_lock* lock)
{
	__mutex_lock(&lock->lock);
	rw_lock_waiter* waiter = lock->waiters;
	lock->waiters = nullptr;
	lock->last_waiter = nullptr;
	while (waiter != nullptr) {
		rw_lock_waiter* next = waiter->next;
		WakeWaiter(waiter, B_ERROR);
		waiter = next;
	}
	__mutex_unlock(&lock->lock);
	__mutex_destroy(&lock->lock);
}

status_t
__rw_lock_read_lock(rw_lock* lock)
{
	status_t status = __mutex_lock(&lock->lock);
	if (status != B_OK)
		return status;

	if (lock->writer_count == 0) {
		lock->reader_count++;
		__mutex_unlock(&lock->lock);
		return B_OK;
	}

	if (lock->holder == find_thread(nullptr)) {
		lock->owner_count++;
		__mutex_unlock(&lock->lock);
		return B_OK;
	}

	status_t waited = rw_lock_wait(lock, false);
	__mutex_unlock(&lock->lock);
	return waited;
}

status_t
__rw_lock_read_unlock(rw_lock* lock)
{
	status_t status = __mutex_lock(&lock->lock);
	if (status != B_OK)
		return status;

	thread_id self = find_thread(nullptr);
	if (lock->holder == self) {
		if (--lock->owner_count > 0) {
			__mutex_unlock(&lock->lock);
			return B_OK;
		}
		lock->writer_count--;
		lock->holder = -1;
		rw_lock_unblock(lock);
		__mutex_unlock(&lock->lock);
		return B_OK;
	}

	if (lock->reader_count <= 0) {
		__mutex_unlock(&lock->lock);
		fprintf(stderr, "librenku: rw_lock not read locked\n");
		return B_ERROR;
	}

	lock->reader_count--;
	rw_lock_unblock(lock);
	__mutex_unlock(&lock->lock);
	return B_OK;
}

status_t
__rw_lock_write_lock(rw_lock* lock)
{
	status_t status = __mutex_lock(&lock->lock);
	if (status != B_OK)
		return status;

	thread_id self = find_thread(nullptr);
	if (lock->reader_count == 0 && lock->writer_count == 0) {
		lock->writer_count++;
		lock->holder = self;
		lock->owner_count = 1;
		__mutex_unlock(&lock->lock);
		return B_OK;
	}

	if (lock->holder == self) {
		lock->owner_count++;
		__mutex_unlock(&lock->lock);
		return B_OK;
	}

	lock->writer_count++;
	status = rw_lock_wait(lock, true);
	if (status != B_OK) {
		__mutex_unlock(&lock->lock);
		return status;
	}

	if (lock->holder != self) {
		__mutex_unlock(&lock->lock);
		fprintf(stderr, "librenku: write locked but holder not set\n");
		return B_ERROR;
	}
	lock->owner_count = 1;
	__mutex_unlock(&lock->lock);
	return B_OK;
}

status_t
__rw_lock_write_unlock(rw_lock* lock)
{
	status_t status = __mutex_lock(&lock->lock);
	if (status != B_OK)
		return status;

	if (lock->holder != find_thread(nullptr)) {
		__mutex_unlock(&lock->lock);
		fprintf(stderr, "librenku: rw_lock not write locked\n");
		return B_ERROR;
	}

	if (--lock->owner_count > 0) {
		__mutex_unlock(&lock->lock);
		return B_OK;
	}

	lock->writer_count--;
	lock->holder = -1;
	rw_lock_unblock(lock);
	__mutex_unlock(&lock->lock);
	return B_OK;
}
