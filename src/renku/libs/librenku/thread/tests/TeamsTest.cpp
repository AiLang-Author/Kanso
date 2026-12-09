#include "core/tests/TestTime.h"
#include <OS.h>

#include <fcntl.h>
#include <signal.h>
#include <sys/prctl.h>
#include <sys/wait.h>
#include <unistd.h>

#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <sstream>
#include <string>
#include <thread>

#include <gtest/gtest.h>

extern char* program_invocation_name;

namespace {



constexpr unsigned long long kPfKthread = 0x00200000ULL;

struct Alarm {
	explicit Alarm(unsigned seconds) { alarm(ScaledSeconds(seconds)); }
	~Alarm() { alarm(0); }
};

struct OwnedChild {
	pid_t pid = -1;

	~OwnedChild() { Stop(); }

	void Stop()
	{
		if (pid <= 0)
			return;
		pid_t id = pid;
		pid = -1;
		// Only this child. It was forked by the test.
		kill(id, SIGKILL);
		waitpid(id, nullptr, 0);
	}
};

bool
ReadAll(const std::string& path, std::string* out)
{
	std::ifstream in(path);
	if (!in)
		return false;
	out->assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
	return true;
}

bool
ReadComm(pid_t pid, std::string* comm)
{
	if (!ReadAll("/proc/" + std::to_string(pid) + "/comm", comm))
		return false;
	while (!comm->empty() && (comm->back() == '\n' || comm->back() == '\r'))
		comm->pop_back();
	return !comm->empty();
}

// flags is the 6th number after the state character (field 9 of stat).
bool
KernelFlag(pid_t pid, bool* known)
{
	*known = false;
	std::string stat;
	if (!ReadAll("/proc/" + std::to_string(pid) + "/stat", &stat))
		return false;
	auto close = stat.rfind(')');
	if (close == std::string::npos)
		return false;
	std::istringstream rest(stat.substr(close + 1));
	std::string state;
	rest >> state;
	long long flags = 0;
	for (int i = 0; i < 6; i++) {
		if (!(rest >> flags))
			return false;
	}
	*known = true;
	return (static_cast<unsigned long long>(flags) & kPfKthread) != 0;
}

bool
StartAndState(pid_t pid, long long* start, char* stateOut)
{
	std::string stat;
	if (!ReadAll("/proc/" + std::to_string(pid) + "/stat", &stat))
		return false;
	auto close = stat.rfind(')');
	if (close == std::string::npos)
		return false;
	std::istringstream rest(stat.substr(close + 1));
	std::string state;
	rest >> state;
	if (state.empty())
		return false;
	*stateOut = state[0];
	long long value = 0;
	// starttime is field 22, the 19th number after the state character.
	for (int i = 0; i < 19; i++) {
		if (!(rest >> value))
			return false;
	}
	*start = value;
	return true;
}

// argv strings are packed at arg_start, and program_invocation_name is
// that address. /proc/self/cmdline's length is arg_end - arg_start, so
// zeroing that many bytes clears every argument, not only argv[0].
// No malloc: the parent is multithreaded and fork left other locks behind.
[[noreturn]] void
ClearArgvAndPause()
{
	char* args = program_invocation_name;
	if (args == nullptr)
		_exit(2);
	int fd = open("/proc/self/cmdline", O_RDONLY | O_CLOEXEC);
	if (fd < 0)
		_exit(3);
	char scratch[65536];
	ssize_t n = read(fd, scratch, sizeof(scratch));
	close(fd);
	if (n <= 0 || n == static_cast<ssize_t>(sizeof(scratch)))
		_exit(4);
	memset(args, 0, static_cast<size_t>(n));
	if (prctl(PR_SET_NAME, "cleared-argv", 0, 0, 0) != 0)
		_exit(6);
	for (;;)
		pause();
}

}  // namespace

TEST(TEAMS_Kernel, OneKernelTeamAndNames)
{
	Alarm alarm(180);
	team_info direct;
	ASSERT_EQ(get_team_info(B_SYSTEM_TEAM, &direct), B_OK);
	EXPECT_EQ(direct.team, B_SYSTEM_TEAM);
	EXPECT_STREQ(direct.args, "kernel_team");
	EXPECT_STREQ(direct.name, "kernel_team");
	EXPECT_EQ(direct.argc, 1);
	EXPECT_EQ(direct.uid, 0u);
	EXPECT_EQ(direct.gid, 0u);
	EXPECT_GT(direct.thread_count, 1);
	EXPECT_EQ(direct.parent, -1);

	int32 cookie = 0;
	int teams = 0;
	int kernelTeams = 0;
	bool sawSelf = false;
	for (;;) {
		team_info info;
		status_t status = get_next_team_info(&cookie, &info);
		if (status != B_OK) {
			EXPECT_EQ(status, B_BAD_TEAM_ID);
			break;
		}
		if (teams == 0) {
			EXPECT_EQ(info.team, B_SYSTEM_TEAM);
			EXPECT_STREQ(info.args, "kernel_team");
		}
		EXPECT_GT(strlen(info.args), 0u) << info.team;
		bool known = false;
		bool kernel = KernelFlag(info.team, &known);
		if (known && kernel) {
			kernelTeams++;
			EXPECT_EQ(info.team, B_SYSTEM_TEAM);
		}
		if (info.team == getpid())
			sawSelf = true;
		teams++;
		ASSERT_LT(teams, 100000);
	}
	EXPECT_EQ(kernelTeams, 1);
	EXPECT_TRUE(sawSelf);
	EXPECT_GT(teams, 1);
}

TEST(TEAMS_Kernel, KernelThreads)
{
	Alarm alarm(180);
	team_info team;
	ASSERT_EQ(get_team_info(B_SYSTEM_TEAM, &team), B_OK);

	int32 cookie = 0;
	int threads = 0;
	pid_t other = -1;
	bool sawKthreadd = false;
	bigtime_t walkedUser = 0;
	bigtime_t walkedKernel = 0;
	for (;;) {
		thread_info info;
		status_t status = get_next_thread_info(B_SYSTEM_TEAM, &cookie, &info);
		if (status != B_OK) {
			EXPECT_EQ(status, B_BAD_VALUE);
			break;
		}
		EXPECT_EQ(info.team, B_SYSTEM_TEAM);
		EXPECT_GT(info.thread, 0);
		EXPECT_GT(strlen(info.name), 0u);

		thread_info one;
		ASSERT_EQ(get_thread_info(info.thread, &one), B_OK);
		EXPECT_EQ(one.team, B_SYSTEM_TEAM);
		EXPECT_EQ(one.thread, info.thread);
		walkedUser += one.user_time;
		walkedKernel += one.kernel_time;

		std::string comm;
		bool matched = false;
		// thread_info.name holds B_OS_NAME_LENGTH - 1 characters.
		const size_t nameMax = sizeof(one.name) - 1;
		for (int attempt = 0; attempt < 5; attempt++) {
			ASSERT_TRUE(ReadComm(info.thread, &comm));
			std::string prefix = comm.size() > nameMax ? comm.substr(0, nameMax) : comm;
			if (prefix == one.name) {
				matched = true;
				break;
			}
			ASSERT_EQ(get_thread_info(info.thread, &one), B_OK);
		}
		EXPECT_TRUE(matched) << info.thread << " api " << one.name << " comm " << comm;

		bool known = false;
		EXPECT_TRUE(KernelFlag(info.thread, &known));
		EXPECT_TRUE(known);
		if (info.thread == B_SYSTEM_TEAM) {
			sawKthreadd = true;
			EXPECT_EQ(comm, "kthreadd");
		} else if (other < 0) {
			other = info.thread;
		}
		threads++;
		ASSERT_LT(threads, 100000);
	}
	EXPECT_TRUE(sawKthreadd);
	EXPECT_GT(other, 0);
	int drift = threads - team.thread_count;
	if (drift < 0)
		drift = -drift;
	EXPECT_LT(drift, 64) << "walk " << threads << " thread_count " << team.thread_count;

	team_usage_info usage;
	ASSERT_EQ(get_team_usage_info(B_SYSTEM_TEAM, B_TEAM_USAGE_SELF, &usage), B_OK);
	EXPECT_GT(usage.user_time + usage.kernel_time, 0);
	bigtime_t userGap = usage.user_time > walkedUser
		? usage.user_time - walkedUser : walkedUser - usage.user_time;
	bigtime_t kernelGap = usage.kernel_time > walkedKernel
		? usage.kernel_time - walkedKernel : walkedKernel - usage.kernel_time;
	// Threads start and stop during the walk. A few seconds of drift is
	// the scan, not a second copy of every thread.
	EXPECT_LT(userGap, 5000000);
	EXPECT_LT(kernelGap, 5000000);

	team_info denied;
	EXPECT_EQ(get_team_info(other, &denied), B_BAD_TEAM_ID);
	EXPECT_EQ(get_team_usage_info(other, B_TEAM_USAGE_SELF, &usage), B_BAD_TEAM_ID);
	thread_info deniedThread;
	EXPECT_EQ(get_next_thread_info(other, &cookie, &deniedThread), B_BAD_TEAM_ID);
}

TEST(TEAMS_Kernel, RefusesToHurtKernel)
{
	Alarm alarm(30);
	pid_t other = -1;
	int32 cookie = 0;
	for (;;) {
		thread_info info;
		status_t status = get_next_thread_info(B_SYSTEM_TEAM, &cookie, &info);
		if (status != B_OK)
			break;
		if (info.thread != B_SYSTEM_TEAM) {
			other = info.thread;
			break;
		}
	}
	ASSERT_GT(other, 0);

	long long start = 0;
	char state = 0;
	ASSERT_TRUE(StartAndState(other, &start, &state));
	std::string comm;
	ASSERT_TRUE(ReadComm(B_SYSTEM_TEAM, &comm));
	EXPECT_EQ(comm, "kthreadd");

	// Signal 0 for send_signal. The other three return before any kill.
	EXPECT_EQ(kill_team(B_SYSTEM_TEAM), B_NOT_ALLOWED);
	EXPECT_EQ(kill_team(other), B_NOT_ALLOWED);
	EXPECT_EQ(send_signal(B_SYSTEM_TEAM, 0), B_NOT_ALLOWED);
	EXPECT_EQ(send_signal(other, 0), B_NOT_ALLOWED);
	EXPECT_EQ(kill_thread(B_SYSTEM_TEAM), B_NOT_ALLOWED);
	EXPECT_EQ(kill_thread(other), B_NOT_ALLOWED);
	EXPECT_EQ(set_thread_priority(B_SYSTEM_TEAM, B_LOW_PRIORITY), B_NOT_ALLOWED);
	EXPECT_EQ(set_thread_priority(other, B_LOW_PRIORITY), B_NOT_ALLOWED);

	long long startAfter = 0;
	char stateAfter = 0;
	ASSERT_TRUE(StartAndState(other, &startAfter, &stateAfter));
	EXPECT_EQ(startAfter, start);
	EXPECT_NE(stateAfter, 'Z');
	bool known = false;
	EXPECT_TRUE(KernelFlag(other, &known));
	EXPECT_TRUE(known);
	ASSERT_TRUE(ReadComm(B_SYSTEM_TEAM, &comm));
	EXPECT_EQ(comm, "kthreadd");
	ASSERT_TRUE(StartAndState(B_SYSTEM_TEAM, &startAfter, &stateAfter));
	EXPECT_NE(stateAfter, 'Z');
}

TEST(TEAMS_Kernel, ClearedArgvUsesComm)
{
	Alarm alarm(30);
	OwnedChild child;
	child.pid = fork();
	ASSERT_GE(child.pid, 0);
	if (child.pid == 0)
		ClearArgvAndPause();

	team_info info;
	memset(&info, 0, sizeof(info));
	bool named = false;
	status_t last = B_ERROR;
	for (int i = 0; i < 40; i++) {
		int status = 0;
		pid_t reaped = waitpid(child.pid, &status, WNOHANG);
		if (reaped == child.pid) {
			child.pid = -1;
			FAIL() << "child exited " << status;
			return;
		}
		last = get_team_info(child.pid, &info);
		if (last == B_OK && strcmp(info.args, "cleared-argv") == 0) {
			named = true;
			break;
		}
		std::this_thread::sleep_for(std::chrono::milliseconds(ScaledMillis(50)));
	}
	if (!named) {
		std::string cmd;
		std::string comm;
		ReadAll("/proc/" + std::to_string(child.pid) + "/cmdline", &cmd);
		ReadComm(child.pid, &comm);
		std::string shown;
		for (unsigned char byte : cmd) {
			if (byte == 0)
				shown.push_back('|');
			else if (byte >= 32 && byte < 127)
				shown.push_back(static_cast<char>(byte));
			else
				shown.push_back('?');
		}
		ADD_FAILURE() << "status " << last << " args [" << info.args
			<< "] comm [" << comm << "] cmdline [" << shown << "]";
	}
	ASSERT_TRUE(named);
	EXPECT_EQ(info.argc, 1);
	EXPECT_GT(strlen(info.args), 0u);
	child.Stop();
}

TEST(TEAMS_Kernel, BusyChildUsageRises)
{
	Alarm alarm(30);
	OwnedChild child;
	child.pid = fork();
	ASSERT_GE(child.pid, 0);
	if (child.pid == 0) {
		volatile uint64_t n = 0;
		for (;;)
			n++;
	}

	team_usage_info before;
	ASSERT_EQ(get_team_usage_info(child.pid, B_TEAM_USAGE_SELF, &before), B_OK);
	thread_info threadBefore;
	ASSERT_EQ(get_thread_info(child.pid, &threadBefore), B_OK);
	EXPECT_EQ(threadBefore.team, child.pid);

	std::this_thread::sleep_for(std::chrono::milliseconds(ScaledMillis(1000)));

	team_usage_info after;
	ASSERT_EQ(get_team_usage_info(child.pid, B_TEAM_USAGE_SELF, &after), B_OK);
	thread_info threadAfter;
	ASSERT_EQ(get_thread_info(child.pid, &threadAfter), B_OK);
	EXPECT_GT(after.user_time, before.user_time);
	EXPECT_GT(threadAfter.user_time, threadBefore.user_time);
	EXPECT_EQ(threadAfter.team, child.pid);

	int32 cookie = 0;
	thread_info walked;
	ASSERT_EQ(get_next_thread_info(child.pid, &cookie, &walked), B_OK);
	EXPECT_EQ(walked.thread, child.pid);
	EXPECT_EQ(walked.team, child.pid);
	EXPECT_EQ(get_next_thread_info(child.pid, &cookie, &walked), B_BAD_VALUE);

	team_info team;
	ASSERT_EQ(get_team_info(child.pid, &team), B_OK);
	EXPECT_GT(strlen(team.args), 0u);
	child.Stop();
}
