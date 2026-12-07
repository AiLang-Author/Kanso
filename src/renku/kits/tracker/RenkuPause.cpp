#include "RenkuPause.h"

#include <errno.h>
#include <limits.h>
#include <time.h>

#include <linux/futex.h>
#include <sys/syscall.h>
#include <unistd.h>


namespace {

int*
FutexWord(std::atomic<int>& word)
{
	static_assert(sizeof(std::atomic<int>) == sizeof(int),
		"futex word must be a plain int");
	static_assert(std::atomic<int>::is_always_lock_free,
		"futex word must be lock-free");
	return reinterpret_cast<int*>(&word);
}


int
futex_wait(std::atomic<int>& word, int expected, const struct timespec* timeout)
{
	return syscall(SYS_futex, FutexWord(word), FUTEX_WAIT, expected, timeout,
		NULL, 0);
}


int
futex_wake(std::atomic<int>& word)
{
	return syscall(SYS_futex, FutexWord(word), FUTEX_WAKE, INT_MAX, NULL, NULL,
		0);
}

} // namespace


enum {
	kRunning = 0,
	kPaused = 1,
	kQuit = 2
};


RenkuCooperativePause::RenkuCooperativePause()
	:
	fState(kRunning)
{
}


void
RenkuCooperativePause::Pause()
{
	int expected = kRunning;
	fState.compare_exchange_strong(expected, kPaused);
}


void
RenkuCooperativePause::Resume()
{
	int expected = kPaused;
	if (fState.compare_exchange_strong(expected, kRunning))
		futex_wake(fState);
}


void
RenkuCooperativePause::Quit()
{
	fState.store(kQuit);
	futex_wake(fState);
}


bool
RenkuCooperativePause::Checkpoint()
{
	for (;;) {
		int seen = fState.load();
		if (seen == kQuit)
			return false;
		if (seen == kRunning)
			return true;
		futex_wait(fState, kPaused, NULL);
	}
}


bool
RenkuCooperativePause::IsPaused() const
{
	return fState.load() == kPaused;
}


bool
RenkuCooperativePause::QuitRequested() const
{
	return fState.load() == kQuit;
}


RenkuInterruptableSleep::RenkuInterruptableSleep()
	:
	fWord(0)
{
}


bool
RenkuInterruptableSleep::WaitForUs(int64_t microseconds)
{
	if (microseconds < 0)
		microseconds = 0;

	int seen = fWord.load();
	if (seen & 1)
		return false;

	struct timespec timeout;
	timeout.tv_sec = static_cast<time_t>(microseconds / 1000000);
	timeout.tv_nsec = static_cast<long>((microseconds % 1000000) * 1000);
	futex_wait(fWord, seen, &timeout);
	return (fWord.load() & 1) == 0;
}


void
RenkuInterruptableSleep::Wake()
{
	int seen = fWord.load();
	while ((seen & 1) == 0
		&& !fWord.compare_exchange_weak(seen, seen + 2)) {
	}
	futex_wake(fWord);
}


void
RenkuInterruptableSleep::Quit()
{
	int seen = fWord.load();
	while (!fWord.compare_exchange_weak(seen, (seen + 2) | 1)) {
	}
	futex_wake(fWord);
}


bool
RenkuInterruptableSleep::QuitRequested() const
{
	return (fWord.load() & 1) != 0;
}
