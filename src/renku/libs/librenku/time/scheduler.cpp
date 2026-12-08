#include <scheduler.h>

#include <cerrno>
#include <cstdio>
#include <cstring>

#include <fcntl.h>
#include <sched.h>
#include <unistd.h>

namespace {

// Haiku has two scheduler modes. Linux exposes the cpufreq governor.
// "powersave" is power saving. "performance" is low latency. schedutil,
// ondemand, and a missing cpufreq directory are not powersave, so
// get_scheduler_mode reports low latency. set_scheduler_mode writes the
// governor and returns the error if the kernel rejects it.
const char kPowersave[] = "powersave";
const char kPerformance[] = "performance";

status_t
ReadGovernor(char* buf, size_t size)
{
	FILE* file = std::fopen(
		"/sys/devices/system/cpu/cpu0/cpufreq/scaling_governor", "r");
	if (file == nullptr)
		return B_FROM_POSIX_ERROR(errno);
	if (std::fgets(buf, static_cast<int>(size), file) == nullptr) {
		const int err = errno;
		std::fclose(file);
		return err != 0 ? B_FROM_POSIX_ERROR(err) : B_ERROR;
	}
	std::fclose(file);
	const size_t length = std::strlen(buf);
	if (length > 0 && buf[length - 1] == '\n')
		buf[length - 1] = '\0';
	return B_OK;
}

bool
GovernorAvailable(const char* name)
{
	FILE* file = std::fopen(
		"/sys/devices/system/cpu/cpu0/cpufreq/scaling_available_governors",
		"r");
	if (file == nullptr)
		return false;
	char line[256];
	const bool got = std::fgets(line, sizeof(line), file) != nullptr;
	std::fclose(file);
	if (!got)
		return false;
	const size_t nameLength = std::strlen(name);
	for (const char* p = line; (p = std::strstr(p, name)) != nullptr;
			p += nameLength) {
		const bool start = p == line || p[-1] == ' ';
		const char after = p[nameLength];
		if (start && (after == '\0' || after == ' ' || after == '\n'))
			return true;
	}
	return false;
}

status_t
WriteGovernor(const char* name)
{
	if (!GovernorAvailable(name))
		return B_NOT_SUPPORTED;
	bool wrote = false;
	for (uint32 cpu = 0; cpu < 256; ++cpu) {
		char path[128];
		std::snprintf(path, sizeof(path),
			"/sys/devices/system/cpu/cpu%u/cpufreq/scaling_governor", cpu);
		const int fd = ::open(path, O_WRONLY | O_CLOEXEC);
		if (fd < 0) {
			if (errno != ENOENT)
				return B_FROM_POSIX_ERROR(errno);
			char cpuPath[96];
			std::snprintf(cpuPath, sizeof(cpuPath),
				"/sys/devices/system/cpu/cpu%u", cpu);
			if (::access(cpuPath, F_OK) != 0)
				break;
			continue;
		}
		const size_t length = std::strlen(name);
		const ssize_t n = ::write(fd, name, length);
		const int err = errno;
		::close(fd);
		if (n < 0)
			return B_FROM_POSIX_ERROR(err);
		if (static_cast<size_t>(n) != length)
			return B_ERROR;
		wrote = true;
	}
	return wrote ? B_OK : B_NOT_SUPPORTED;
}

}  // namespace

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

extern "C" status_t
set_scheduler_mode(int32 mode)
{
	if (mode == SCHEDULER_MODE_POWER_SAVING)
		return WriteGovernor(kPowersave);
	if (mode == SCHEDULER_MODE_LOW_LATENCY)
		return WriteGovernor(kPerformance);
	return B_BAD_VALUE;
}

extern "C" int32
get_scheduler_mode(void)
{
	char governor[64];
	if (ReadGovernor(governor, sizeof(governor)) != B_OK)
		return SCHEDULER_MODE_LOW_LATENCY;
	if (std::strcmp(governor, kPowersave) == 0)
		return SCHEDULER_MODE_POWER_SAVING;
	return SCHEDULER_MODE_LOW_LATENCY;
}
