#include <OS.h>
#include <ByteOrder.h>
#include <drivers/safemode_settings.h>
#include <locks.h>
#include <scheduler.h>
#include <umask.h>

#include <atomic>
#include <cerrno>
#include <chrono>
#include <csignal>
#include <cstring>
#include <ctime>
#include <pthread.h>
#include <signal.h>
#include <thread>
#include <unistd.h>
#include <vector>

#include <gtest/gtest.h>
#include <sys/stat.h>

namespace {

void
EmptySignal(int)
{
}

class SignalGuard {
public:
	SignalGuard(int sig, void (*handler)(int))
		: fSig(sig)
	{
		struct sigaction action;
		std::memset(&action, 0, sizeof(action));
		action.sa_handler = handler;
		sigemptyset(&action.sa_mask);
		sigaction(fSig, &action, &fOld);
	}

	~SignalGuard()
	{
		sigaction(fSig, &fOld, nullptr);
	}

private:
	int fSig;
	struct sigaction fOld;
};

}  // namespace

TEST(L1_Time, SystemTimeIsMonotonic)
{
	const bigtime_t first = system_time();
	const bigtime_t second = system_time();
	EXPECT_GE(second, first);

	const bigtime_t before = system_time();
	EXPECT_EQ(snooze(40000), B_OK);
	const bigtime_t after = system_time();
	EXPECT_GE(after - before, 30000);
	EXPECT_LT(after - before, 500000);
}

TEST(L1_Time, SystemTimeNsecsMatchesMicros)
{
	const bigtime_t us = system_time();
	const nanotime_t ns = system_time_nsecs();
	EXPECT_GE(ns / 1000, us);
	EXPECT_LT(ns / 1000 - us, 5000);
}

TEST(L1_Time, RealTimeMatchesWallClock)
{
	const unsigned long clock = real_time_clock();
	const time_t now = std::time(nullptr);
	EXPECT_NEAR(static_cast<double>(clock), static_cast<double>(now), 2.0);
	const bigtime_t us = real_time_clock_usecs();
	EXPECT_GE(us / 1000000, static_cast<bigtime_t>(clock));
	EXPECT_LE(us / 1000000, static_cast<bigtime_t>(clock) + 1);
}

TEST(L1_Time, ZeroAndNegativeSnoozeReturnImmediately)
{
	const bigtime_t start = system_time();
	EXPECT_EQ(snooze(0), B_OK);
	EXPECT_EQ(snooze(-1), B_OK);
	EXPECT_LT(system_time() - start, 50000);
}

TEST(L1_Time, AbsoluteDeadlineInThePastReturnsOk)
{
	const bigtime_t start = system_time();
	EXPECT_EQ(snooze_until(system_time() - 1000000, B_SYSTEM_TIMEBASE), B_OK);
	EXPECT_EQ(snooze_etc(0, B_SYSTEM_TIMEBASE, B_ABSOLUTE_TIMEOUT), B_OK);
	EXPECT_LT(system_time() - start, 50000);
}

TEST(L1_Time, SnoozeUntilFutureDeadline)
{
	const bigtime_t start = system_time();
	const bigtime_t deadline = start + 50000;
	EXPECT_EQ(snooze_until(deadline, B_SYSTEM_TIMEBASE), B_OK);
	const bigtime_t elapsed = system_time() - start;
	EXPECT_GE(elapsed, 30000);
	EXPECT_LT(elapsed, 400000);
}

TEST(L1_Time, SnoozeInterruptedWithCanInterrupt)
{
	SignalGuard guard(SIGUSR1, EmptySignal);
	std::atomic<bool> started{false};
	const pthread_t self = pthread_self();
	std::thread killer([&] {
		while (!started.load())
			std::this_thread::yield();
		std::this_thread::sleep_for(std::chrono::milliseconds(40));
		pthread_kill(self, SIGUSR1);
	});

	started.store(true);
	const bigtime_t start = system_time();
	const status_t status = snooze_etc(2000000, B_SYSTEM_TIMEBASE,
		B_RELATIVE_TIMEOUT | B_CAN_INTERRUPT);
	const bigtime_t elapsed = system_time() - start;
	killer.join();

	EXPECT_EQ(status, B_INTERRUPTED);
	EXPECT_LT(elapsed, 500000);
}

TEST(L1_Time, SnoozeWithoutCanInterruptFinishes)
{
	SignalGuard guard(SIGUSR1, EmptySignal);
	std::atomic<bool> started{false};
	const pthread_t self = pthread_self();
	std::thread killer([&] {
		while (!started.load())
			std::this_thread::yield();
		std::this_thread::sleep_for(std::chrono::milliseconds(30));
		pthread_kill(self, SIGUSR1);
	});

	started.store(true);
	const bigtime_t start = system_time();
	const status_t status = snooze_etc(100000, B_SYSTEM_TIMEBASE,
		B_RELATIVE_TIMEOUT);
	const bigtime_t elapsed = system_time() - start;
	killer.join();

	EXPECT_EQ(status, B_OK);
	EXPECT_GE(elapsed, 70000);
	EXPECT_LT(elapsed, 800000);
}

TEST(L1_InitOnce, ConcurrentFirstCallRunsOnce)
{
	std::atomic<int> calls{0};
	int32 control = INIT_ONCE_UNINITIALIZED;
	auto init = [](void* data) -> status_t {
		static_cast<std::atomic<int>*>(data)->fetch_add(1);
		std::this_thread::sleep_for(std::chrono::milliseconds(30));
		return B_OK;
	};

	std::vector<std::thread> threads;
	for (int i = 0; i < 8; i++) {
		threads.emplace_back([&] {
			EXPECT_EQ(__init_once(&control, init, &calls), B_OK);
		});
	}
	for (std::thread& thread : threads)
		thread.join();

	EXPECT_EQ(calls.load(), 1);
	EXPECT_EQ(control, INIT_ONCE_INITIALIZED);
	EXPECT_EQ(__init_once(&control, init, &calls), B_OK);
	EXPECT_EQ(calls.load(), 1);
}

TEST(L1_InitOnce, NullArguments)
{
	int32 control = INIT_ONCE_UNINITIALIZED;
	EXPECT_EQ(__init_once(nullptr, [](void*) -> status_t { return B_OK; },
		nullptr), B_BAD_VALUE);
	EXPECT_EQ(__init_once(&control, nullptr, nullptr), B_BAD_VALUE);
	EXPECT_EQ(control, INIT_ONCE_UNINITIALIZED);
}

TEST(L1_Strerror, ErrnoAndStatusShareText)
{
	EXPECT_STREQ(strerror(ENOENT), "No such file or directory");
	EXPECT_STREQ(strerror(B_ENTRY_NOT_FOUND), "No such file or directory");
	EXPECT_STREQ(strerror(B_BAD_SEM_ID), "Bad semaphore ID");
	const char* unknown = strerror(B_GENERAL_ERROR_BASE + 0x50);
	EXPECT_NE(std::strstr(unknown, "Unknown error"), nullptr);

	std::atomic<bool> ok{true};
	std::thread other([&] {
		if (std::strcmp(strerror(ENOENT), "No such file or directory") != 0)
			ok.store(false);
		if (std::strcmp(strerror(B_BAD_PORT_ID), "Bad port ID") != 0)
			ok.store(false);
	});
	EXPECT_STREQ(strerror(B_BAD_INDEX), "Index not in range for the data set");
	other.join();
	EXPECT_TRUE(ok.load());
}

TEST(L1_ByteOrder, SwapRoundTrips)
{
	const float value = 1.0f;
	const float swapped = __swap_float(value);
	EXPECT_NE(swapped, value);
	EXPECT_EQ(__swap_float(swapped), value);

	const double wide = 1.0;
	const double swappedWide = __swap_double(wide);
	EXPECT_NE(swappedWide, wide);
	EXPECT_EQ(__swap_double(swappedWide), wide);
}

TEST(L1_Umask, CapturesLoadTimeUmask)
{
	const mode_t current = ::umask(0);
	::umask(current);
	const mode_t captured = __gUmask;
	EXPECT_EQ(captured, current);

	::umask(077);
	EXPECT_EQ(__gUmask, captured);
	::umask(current);
}

TEST(L1_SystemInfo, FillsWhatLinuxKnows)
{
	EXPECT_EQ(get_system_info(nullptr), B_BAD_VALUE);
	system_info info;
	ASSERT_EQ(get_system_info(&info), B_OK);
	EXPECT_GT(info.cpu_count, 0u);
	EXPECT_GT(info.max_pages, 0u);
	EXPECT_GT(info.boot_time, 0);
	EXPECT_NE(info.kernel_name[0], '\0');
	EXPECT_EQ(info.max_sems, 0u);
	EXPECT_EQ(info.used_ports, 0u);
	EXPECT_EQ(info.kernel_build_date[0], '\0');
	EXPECT_EQ(info.kernel_version, 0);
}

TEST(L1_Scheduler, PriorityTableAndLatency)
{
	EXPECT_EQ(suggest_thread_priority(B_MIDI_PROCESSING, 0, 0, 0), 0x78);
	EXPECT_EQ(suggest_thread_priority(B_NUMBER_CRUNCHING, 0, 0, 0), 0x05);
	EXPECT_EQ(suggest_thread_priority(B_DEFAULT_MEDIA_PRIORITY, 0, 0, 0), 0x0a);
	EXPECT_GT(estimate_max_scheduling_latency(-1), 0);
}

TEST(L1_Safemode, MissingSettingReturnsDefault)
{
	EXPECT_FALSE(__get_safemode_boolean("safemode", false));
	EXPECT_TRUE(__get_safemode_boolean("safemode", true));
}

TEST(L1_Cpuid, LeafZeroVendorAndBadCpu)
{
	cpuid_info info;
	std::memset(&info, 0, sizeof(info));
	ASSERT_EQ(get_cpuid(&info, 0, 0), B_OK);
	EXPECT_GE(info.eax_0.max_eax, 1u);
	char vendor[13];
	std::memcpy(vendor, info.eax_0.vendor_id, 12);
	vendor[12] = '\0';
	EXPECT_EQ(std::strlen(vendor), 12u);
	for (int i = 0; i < 12; i++)
		EXPECT_TRUE(vendor[i] >= 32 && vendor[i] < 127);
	EXPECT_EQ(get_cpuid(nullptr, 0, 0), B_BAD_VALUE);
	EXPECT_EQ(get_cpuid(&info, 0, 100000), B_BAD_VALUE);
}

TEST(L1_DebugPrintf, WritesTheFormattedLine)
{
	EXPECT_EQ(debug_printf("l1-debug %d\n", 7), 11);
}

TEST(L1_PageSize, MatchesHost)
{
	const long page = ::sysconf(_SC_PAGESIZE);
	EXPECT_EQ(page, static_cast<long>(B_PAGE_SIZE));
}

TEST(L1_Debugger, PrintsAndRaisesTrap)
{
	static volatile sig_atomic_t hits = 0;
	SignalGuard guard(SIGTRAP, [](int) { hits = 1; });
	hits = 0;
	debugger("l1");
	EXPECT_EQ(hits, 1);

	const int wasEnabled = disable_debugger(1);
	EXPECT_EQ(wasEnabled, 1);
	hits = 0;
	debugger("disabled");
	EXPECT_EQ(hits, 0);
	EXPECT_EQ(disable_debugger(0), 0);
}
