// Port of Kanso libroot locks/recursive_lock.cpp. The struct layout is
// unchanged; the embedded mutex is the futex mutex in Mutex.cpp.
#include <locks.h>

#include <OS.h>

#include <stdio.h>
#include <stdlib.h>

static thread_id
Holder(const recursive_lock* lock)
{
	return atomic_get(const_cast<int32*>(&lock->holder));
}

static void
SetHolder(recursive_lock* lock, thread_id thread)
{
	atomic_set(&lock->holder, thread);
}

int32
__recursive_lock_get_recursion(recursive_lock* lock)
{
	if (Holder(lock) == find_thread(nullptr))
		return atomic_get(&lock->recursion);
	return -1;
}

void
__recursive_lock_init(recursive_lock* lock, const char* name)
{
	__recursive_lock_init_etc(lock, name, 0);
}

void
__recursive_lock_init_etc(recursive_lock* lock, const char* name, uint32 flags)
{
	SetHolder(lock, -1);
	atomic_set(&lock->recursion, 0);
	__mutex_init_etc(&lock->lock, name, flags);
}

void
__recursive_lock_destroy(recursive_lock* lock)
{
	if (lock == nullptr)
		return;
	__mutex_destroy(&lock->lock);
}

status_t
__recursive_lock_lock(recursive_lock* lock)
{
	thread_id thread = find_thread(nullptr);
	if (thread != Holder(lock)) {
		status_t status = __mutex_lock(&lock->lock);
		if (status != B_OK)
			return status;
		SetHolder(lock, thread);
	}
	atomic_add(&lock->recursion, 1);
	return B_OK;
}

void
__recursive_lock_unlock(recursive_lock* lock)
{
	if (find_thread(nullptr) != Holder(lock)) {
		fprintf(stderr, "libkanso: recursive_lock unlocked by non-holder\n");
		abort();
	}
	if (atomic_add(&lock->recursion, -1) == 1) {
		SetHolder(lock, -1);
		__mutex_unlock(&lock->lock);
	}
}
