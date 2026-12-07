#include <locks.h>

#include <cerrno>
#include <climits>

#include <linux/futex.h>
#include <sys/syscall.h>
#include <unistd.h>

namespace {

constexpr int32 kInitializing = -2;

void
FutexWait(int32* address, int32 expected)
{
	(void)::syscall(SYS_futex, address, FUTEX_WAIT | FUTEX_PRIVATE_FLAG,
		expected, nullptr, nullptr, 0);
}

void
FutexWakeAll(int32* address)
{
	(void)::syscall(SYS_futex, address, FUTEX_WAKE | FUTEX_PRIVATE_FLAG,
		INT_MAX, nullptr, nullptr, 0);
}

}  // namespace

// Same control word as Haiku (INIT_ONCE_UNINITIALIZED -1, then -2 while
// the first caller runs init, then INIT_ONCE_INITIALIZED -4). Waiters
// block on a futex on that word instead of a semaphore. The init status
// is ignored and the word is still marked initialized, matching upstream.
extern "C" status_t
__init_once(int32* control, status_t (*initRoutine)(void*), void* data)
{
	if (control == nullptr || initRoutine == nullptr)
		return B_BAD_VALUE;

	int32 expected = INIT_ONCE_UNINITIALIZED;
	if (__atomic_compare_exchange_n(control, &expected, kInitializing,
			false, __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE)) {
		(void)initRoutine(data);
		__atomic_store_n(control, static_cast<int32>(INIT_ONCE_INITIALIZED),
			__ATOMIC_RELEASE);
		FutexWakeAll(control);
		return B_OK;
	}

	for (;;) {
		const int32 value = __atomic_load_n(control, __ATOMIC_ACQUIRE);
		if (value == INIT_ONCE_INITIALIZED)
			return B_OK;
		FutexWait(control, value);
	}
}
