#include <scheduler.h>

#include <sched.h>

namespace {

struct WhatPriority {
	uint32 what;
	int32 priority;
};

// Upstream libroot scheduler.c. period, jitter, and length are unused there.
const WhatPriority kWhatPriority[] = {
	{B_MIDI_PROCESSING, 0x78},
	{B_AUDIO_RECORDING | B_AUDIO_PLAYBACK, 0x73},
	{B_LIVE_AUDIO_MANIPULATION, 0x6e},
	{B_VIDEO_RECORDING, 0x19},
	{B_VIDEO_PLAYBACK, 0x14},
	{B_USER_INPUT_HANDLING, 0x0f},
	{B_LIVE_VIDEO_MANIPULATION, 0x0e},
	{B_LIVE_3D_RENDERING, 0x0c},
	{B_STATUS_RENDERING, 0xa},
	{B_OFFLINE_PROCESSING, 0x06},
	{B_NUMBER_CRUNCHING, 0x05},
	{static_cast<uint32>(-1), -1}
};

}  // namespace

extern "C" int32
suggest_thread_priority(uint32 what, int32 period, bigtime_t jitter,
	bigtime_t length)
{
	(void)period;
	(void)jitter;
	(void)length;

	int32 priority = what == B_DEFAULT_MEDIA_PRIORITY ? 0x0a : 0;
	for (int i = 0; kWhatPriority[i].what != static_cast<uint32>(-1); i++) {
		if ((what & kWhatPriority[i].what) != 0) {
			priority = kWhatPriority[i].priority;
			break;
		}
	}
	return priority;
}

// Haiku asks the kernel. We have no per-team scheduler latency, so this is
// the process SCHED_RR timeslice for every thread id, or 10 ms if that fails.
extern "C" bigtime_t
estimate_max_scheduling_latency(thread_id thread)
{
	(void)thread;
	struct timespec interval;
	if (::sched_rr_get_interval(0, &interval) == 0) {
		const bigtime_t us = static_cast<bigtime_t>(interval.tv_sec) * 1000000
			+ interval.tv_nsec / 1000;
		// SCHED_OTHER can report a zero quantum. Haiku's latency is never 0.
		if (us > 0)
			return us;
	}
	return 10000;
}
