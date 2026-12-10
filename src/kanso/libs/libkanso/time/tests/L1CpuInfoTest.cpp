#include <OS.h>

#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <thread>
#include <vector>

#include <fcntl.h>
#include <unistd.h>

#include <gtest/gtest.h>

#include "core/tests/TestTime.h"

namespace {

bool
ScalingFreqFileExists(uint32 cpu)
{
	char path[96];
	std::snprintf(path, sizeof(path),
		"/sys/devices/system/cpu/cpu%u/cpufreq/scaling_cur_freq", cpu);
	const int fd = ::open(path, O_RDONLY | O_CLOEXEC);
	if (fd < 0)
		return false;
	::close(fd);
	return true;
}

bool
OnlineFileSaysOffline(uint32 cpu)
{
	char path[96];
	std::snprintf(path, sizeof(path),
		"/sys/devices/system/cpu/cpu%u/online", cpu);
	const int fd = ::open(path, O_RDONLY | O_CLOEXEC);
	if (fd < 0)
		return false;
	char buf[8] = {};
	const ssize_t n = ::pread(fd, buf, sizeof(buf) - 1, 0);
	::close(fd);
	return n > 0 && buf[0] == '0';
}

bigtime_t
SumActive(const std::vector<cpu_info>& cpus)
{
	bigtime_t sum = 0;
	for (const cpu_info& cpu : cpus)
		sum += cpu.active_time;
	return sum;
}

}  // namespace

TEST(L1_CpuInfo, ActiveTimeDoesNotGoDown)
{
	system_info sys;
	ASSERT_EQ(get_system_info(&sys), B_OK);
	ASSERT_GT(sys.cpu_count, 0u);

	std::vector<cpu_info> first(sys.cpu_count);
	ASSERT_EQ(get_cpu_info(0, sys.cpu_count, first.data()), B_OK);
	std::vector<cpu_info> second(sys.cpu_count);
	ASSERT_EQ(get_cpu_info(0, sys.cpu_count, second.data()), B_OK);

	for (uint32 i = 0; i < sys.cpu_count; ++i) {
		EXPECT_GE(second[i].active_time, first[i].active_time) << i;
		if (OnlineFileSaysOffline(i))
			EXPECT_FALSE(first[i].enabled) << i;
		else
			EXPECT_TRUE(first[i].enabled) << i;
		if (ScalingFreqFileExists(i)) {
			EXPECT_GT(first[i].current_frequency, 0u) << i;
			EXPECT_EQ(first[i].current_frequency % 1000, 0u) << i;
		} else {
			EXPECT_EQ(first[i].current_frequency, 0u) << i;
		}
	}
	EXPECT_GT(SumActive(first), 0);
}

TEST(L1_CpuInfo, ActiveTimeRisesWhileSpinning)
{
	system_info sys;
	ASSERT_EQ(get_system_info(&sys), B_OK);
	ASSERT_GT(sys.cpu_count, 0u);

	std::vector<cpu_info> before(sys.cpu_count);
	ASSERT_EQ(get_cpu_info(0, sys.cpu_count, before.data()), B_OK);

	std::atomic<bool> run{true};
	std::thread spinner([&run] {
		volatile std::uint64_t sink = 0;
		while (run.load(std::memory_order_relaxed))
			++sink;
	});
	std::this_thread::sleep_for(std::chrono::milliseconds(ScaledMillis(100)));
	run.store(false, std::memory_order_relaxed);
	spinner.join();

	std::vector<cpu_info> after(sys.cpu_count);
	ASSERT_EQ(get_cpu_info(0, sys.cpu_count, after.data()), B_OK);
	EXPECT_GT(SumActive(after), SumActive(before));
	for (uint32 i = 0; i < sys.cpu_count; ++i)
		EXPECT_GE(after[i].active_time, before[i].active_time) << i;
}

TEST(L1_CpuInfo, BadArgs)
{
	system_info sys;
	ASSERT_EQ(get_system_info(&sys), B_OK);
	ASSERT_GT(sys.cpu_count, 0u);

	cpu_info info;
	std::memset(&info, 0, sizeof(info));
	EXPECT_EQ(get_cpu_info(0, 1, nullptr), B_BAD_VALUE);
	EXPECT_EQ(get_cpu_info(0, 0, nullptr), B_BAD_VALUE);
	EXPECT_EQ(get_cpu_info(0, sys.cpu_count + 1, &info), B_BAD_VALUE);
	EXPECT_EQ(get_cpu_info(sys.cpu_count, 1, &info), B_BAD_VALUE);
	EXPECT_EQ(get_cpu_info(0xffffffffu, 1, &info), B_BAD_VALUE);
	EXPECT_EQ(get_cpu_info(0, 0, &info), B_OK);

	ASSERT_EQ(get_cpu_info(0, 1, &info), B_OK);
	std::vector<cpu_info> all(sys.cpu_count);
	ASSERT_EQ(get_cpu_info(0, sys.cpu_count, all.data()), B_OK);
	EXPECT_GE(all[0].active_time, info.active_time);
}
