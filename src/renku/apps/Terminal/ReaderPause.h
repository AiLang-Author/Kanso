/*
 * Cooperative pause for Terminal's pty reader.
 * Replaces suspend_thread(): the reader blocks on a flag + futex at a
 * safe point, and an eventfd interrupts poll() so it can reach that point.
 */
#ifndef READER_PAUSE_H
#define READER_PAUSE_H


#include <stdint.h>


class ReaderPause {
public:
								ReaderPause();
								~ReaderPause();

								ReaderPause(const ReaderPause&) = delete;
								ReaderPause& operator=(const ReaderPause&) = delete;

			void				Pause();
			void				Resume();
			void				RequestQuit();

			// Blocks while paused. Returns false if quit was requested.
			bool				WaitWhilePaused();
			bool				IsPaused() const;
			bool				Quitting() const;

			int					WakeFd() const
									{ return fWakeFd; }
			void				DrainWake();

private:
			void				_WakeWaiters();

			// Bit 0: paused. Bit 1: quit. Futex word.
			uint32_t			fState;
			int					fWakeFd;
};


#endif	// READER_PAUSE_H
