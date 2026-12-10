#ifndef KANSO_PAUSE_H
#define KANSO_PAUSE_H

#include <atomic>
#include <cstdint>

// Cooperative pause for the copy/move status window. The worker calls
// Checkpoint() between units of work. Pause() makes the next checkpoint
// wait; Resume() wakes it; Quit() wakes it and Checkpoint() returns false.
// This replaces suspend_thread on the worker (StatusWindow.cpp).
class KansoCooperativePause {
public:
								KansoCooperativePause();

			void				Pause();
			void				Resume();
			void				Quit();
			bool				Checkpoint();

			bool				IsPaused() const;
			bool				QuitRequested() const;

private:
			// 0 running, 1 paused, 2 quit. Also the futex word.
			std::atomic<int>	fState;
};


// Timed sleep another thread can wake or cancel. Replaces the
// suspend_thread/resume_thread pair that kicked StandAloneTaskLoop out of
// snooze (TaskLoop.cpp).
class KansoInterruptableSleep {
public:
								KansoInterruptableSleep();

			// Relative wait. Returns false if Quit() was requested.
			bool				WaitForUs(int64_t microseconds);
			void				Wake();
			void				Quit();
			bool				QuitRequested() const;

private:
			// Low bit is the quit flag. The rest is a generation so a
			// Wake/Quit that races the waiter makes FUTEX_WAIT return
			// EAGAIN instead of sleeping through it.
			std::atomic<int>	fWord;
};

#endif
