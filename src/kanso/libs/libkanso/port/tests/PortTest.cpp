#include "port/Port.h"
#include "core/Timeout.h"

#include <OS.h>

#include <sys/epoll.h>
#include <sys/wait.h>
#include <unistd.h>

#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <pthread.h>
#include <signal.h>
#include <thread>
#include <vector>

namespace BPrivate {
port_id get_launch_daemon_port();
}

#include <gtest/gtest.h>

namespace {

int64_t
ElapsedMs(std::chrono::steady_clock::time_point start)
{
	return std::chrono::duration_cast<std::chrono::milliseconds>(
		std::chrono::steady_clock::now() - start).count();
}

void
OnSigUsr1(int)
{
}

}  // namespace

TEST(L6_Port, FifoOrder)
{
	port_id port = create_port(8, "fifo");
	ASSERT_GT(port, 0);

	for (int32 i = 0; i < 8; i++) {
		char byte = static_cast<char>('a' + i);
		ASSERT_EQ(write_port(port, 100 + i, &byte, 1), B_OK);
	}

	for (int32 i = 0; i < 8; i++) {
		int32 code = -1;
		char byte = 0;
		ASSERT_EQ(read_port(port, &code, &byte, 1), 1);
		EXPECT_EQ(code, 100 + i);
		EXPECT_EQ(byte, static_cast<char>('a' + i));
	}
	EXPECT_EQ(port_count(port), 0);
	ASSERT_EQ(delete_port(port), B_OK);
}

TEST(L6_Port, ZeroLengthMessage)
{
	port_id port = create_port(2, "doorbell");
	ASSERT_GT(port, 0);
	ASSERT_EQ(write_port(port, 42, nullptr, 0), B_OK);
	EXPECT_EQ(port_count(port), 1);

	ssize_t size = port_buffer_size_etc(port, B_RELATIVE_TIMEOUT, 0);
	EXPECT_EQ(size, 0);

	int32 code = -1;
	EXPECT_EQ(read_port(port, &code, nullptr, 0), 0);
	EXPECT_EQ(code, 42);
	EXPECT_EQ(port_count(port), 0);
	ASSERT_EQ(delete_port(port), B_OK);
}

TEST(L6_Port, ShortReadTruncatesAndConsumes)
{
	port_id port = create_port(1, "trunc");
	ASSERT_GT(port, 0);
	const char data[] = "abcdefgh";
	ASSERT_EQ(write_port(port, 7, data, 8), B_OK);

	char small[3] = {};
	int32 code = -1;
	EXPECT_EQ(read_port(port, &code, small, 3), 3);
	EXPECT_EQ(code, 7);
	EXPECT_EQ(std::memcmp(small, "abc", 3), 0);
	EXPECT_EQ(port_count(port), 0);

	ssize_t again = read_port_etc(port, &code, small, 3, B_RELATIVE_TIMEOUT, 0);
	EXPECT_EQ(again, B_WOULD_BLOCK);
	ASSERT_EQ(delete_port(port), B_OK);
}

TEST(L6_Port, CapacityBlocksThenTimesOut)
{
	port_id port = create_port(1, "cap");
	ASSERT_GT(port, 0);
	ASSERT_EQ(write_port(port, 1, "x", 1), B_OK);

	EXPECT_EQ(write_port_etc(port, 2, "y", 1, B_RELATIVE_TIMEOUT, 0),
		B_WOULD_BLOCK);

	auto start = std::chrono::steady_clock::now();
	status_t status = write_port_etc(port, 2, "y", 1, B_RELATIVE_TIMEOUT, 80000);
	int64_t elapsed = ElapsedMs(start);
	EXPECT_EQ(status, B_TIMED_OUT);
	EXPECT_GE(elapsed, 50);
	EXPECT_LT(elapsed, 1000);

	int32 code = 0;
	char byte = 0;
	std::atomic<status_t> blocked{B_ERROR};
	std::thread writer([&] {
		blocked = write_port_etc(port, 3, "z", 1, B_RELATIVE_TIMEOUT, 2000000);
	});
	std::this_thread::sleep_for(std::chrono::milliseconds(50));
	ASSERT_EQ(read_port(port, &code, &byte, 1), 1);
	EXPECT_EQ(code, 1);
	writer.join();
	EXPECT_EQ(blocked.load(), B_OK);
	ASSERT_EQ(read_port(port, &code, &byte, 1), 1);
	EXPECT_EQ(code, 3);
	EXPECT_EQ(byte, 'z');
	ASSERT_EQ(delete_port(port), B_OK);
}

TEST(L6_Port, EmptyBufferSizeTimesOut)
{
	port_id port = create_port(1, "empty-size");
	ASSERT_GT(port, 0);
	EXPECT_EQ(port_buffer_size_etc(port, B_RELATIVE_TIMEOUT, 0), B_WOULD_BLOCK);

	auto start = std::chrono::steady_clock::now();
	ssize_t size = port_buffer_size_etc(port, B_RELATIVE_TIMEOUT, 80000);
	int64_t elapsed = ElapsedMs(start);
	EXPECT_EQ(size, B_TIMED_OUT);
	EXPECT_GE(elapsed, 50);
	EXPECT_LT(elapsed, 1000);

	int64_t past = kanso::MonotonicMicros() - 1000;
	EXPECT_EQ(port_buffer_size_etc(port, B_ABSOLUTE_TIMEOUT, past), B_TIMED_OUT);

	ASSERT_EQ(write_port(port, 9, "hi", 2), B_OK);
	EXPECT_EQ(port_buffer_size_etc(port, B_ABSOLUTE_TIMEOUT, past), 2);
	EXPECT_EQ(port_count(port), 1);
	ASSERT_EQ(delete_port(port), B_OK);
}

TEST(L6_Port, ReadTimeoutAndQueuedMessageIgnoresExpiry)
{
	port_id port = create_port(1, "expiry");
	ASSERT_GT(port, 0);
	int32 code = 0;
	char byte = 0;
	EXPECT_EQ(read_port_etc(port, &code, &byte, 1, B_RELATIVE_TIMEOUT, 0),
		B_WOULD_BLOCK);

	int64_t past = kanso::MonotonicMicros() - 5000;
	EXPECT_EQ(read_port_etc(port, &code, &byte, 1, B_ABSOLUTE_TIMEOUT, past),
		B_TIMED_OUT);

	ASSERT_EQ(write_port(port, 4, "q", 1), B_OK);
	EXPECT_EQ(read_port_etc(port, &code, &byte, 1, B_ABSOLUTE_TIMEOUT, past), 1);
	EXPECT_EQ(code, 4);
	ASSERT_EQ(delete_port(port), B_OK);
}

TEST(L6_Port, CloseDrainsReadersAndFailsWriters)
{
	port_id port = create_port(2, "close");
	ASSERT_GT(port, 0);
	ASSERT_EQ(write_port(port, 1, "ab", 2), B_OK);
	ASSERT_EQ(write_port(port, 2, "cd", 2), B_OK);

	std::atomic<status_t> writerStatus{B_OK};
	std::thread writer([&] {
		writerStatus = write_port_etc(port, 3, "ef", 2, B_RELATIVE_TIMEOUT,
			2000000);
	});
	std::this_thread::sleep_for(std::chrono::milliseconds(50));
	ASSERT_EQ(close_port(port), B_OK);
	writer.join();
	EXPECT_EQ(writerStatus.load(), B_BAD_PORT_ID);

	auto start = std::chrono::steady_clock::now();
	EXPECT_EQ(write_port_etc(port, 4, "gh", 2, B_RELATIVE_TIMEOUT, 500000),
		B_BAD_PORT_ID);
	EXPECT_LT(ElapsedMs(start), 200);

	int32 code = 0;
	char buf[2] = {};
	EXPECT_EQ(read_port(port, &code, buf, 2), 2);
	EXPECT_EQ(code, 1);
	EXPECT_EQ(read_port(port, &code, buf, 2), 2);
	EXPECT_EQ(code, 2);
	EXPECT_EQ(read_port_etc(port, &code, buf, 2, B_RELATIVE_TIMEOUT, 0),
		B_BAD_PORT_ID);
	EXPECT_EQ(port_count(port), 0);

	port_info info;
	ASSERT_EQ(get_port_info(port, &info), B_OK);
	EXPECT_EQ(info.capacity, 0);
	EXPECT_EQ(info.total_count, 2);
	ASSERT_EQ(delete_port(port), B_OK);
	EXPECT_EQ(delete_port(port), B_BAD_PORT_ID);
}

TEST(L6_Port, CloseWakesBlockedReader)
{
	port_id port = create_port(1, "close-reader");
	ASSERT_GT(port, 0);
	std::atomic<ssize_t> readerStatus{0};
	std::thread reader([&] {
		int32 code = 0;
		char byte = 0;
		readerStatus = read_port_etc(port, &code, &byte, 1, B_RELATIVE_TIMEOUT,
			2000000);
	});
	std::this_thread::sleep_for(std::chrono::milliseconds(50));
	ASSERT_EQ(close_port(port), B_OK);
	reader.join();
	EXPECT_EQ(readerStatus.load(), B_BAD_PORT_ID);
	ASSERT_EQ(delete_port(port), B_OK);
}

TEST(L6_Port, DeleteWakesBlockedReaderAndWriter)
{
	port_id readerPort = create_port(1, "del-r");
	port_id writerPort = create_port(1, "del-w");
	ASSERT_GT(readerPort, 0);
	ASSERT_GT(writerPort, 0);
	ASSERT_EQ(write_port(writerPort, 1, "x", 1), B_OK);

	std::atomic<ssize_t> readerStatus{0};
	std::atomic<status_t> writerStatus{B_OK};
	std::thread reader([&] {
		int32 code = 0;
		char byte = 0;
		readerStatus = read_port_etc(readerPort, &code, &byte, 1,
			B_RELATIVE_TIMEOUT, 2000000);
	});
	std::thread writer([&] {
		writerStatus = write_port_etc(writerPort, 2, "y", 1, B_RELATIVE_TIMEOUT,
			2000000);
	});
	std::this_thread::sleep_for(std::chrono::milliseconds(50));
	ASSERT_EQ(delete_port(readerPort), B_OK);
	ASSERT_EQ(delete_port(writerPort), B_OK);
	reader.join();
	writer.join();
	EXPECT_EQ(readerStatus.load(), B_BAD_PORT_ID);
	EXPECT_EQ(writerStatus.load(), B_BAD_PORT_ID);
	EXPECT_EQ(read_port(readerPort, nullptr, nullptr, 0), B_BAD_PORT_ID);
	EXPECT_EQ(write_port(writerPort, 1, "z", 1), B_BAD_PORT_ID);
}

TEST(L6_Port, UnknownIdIsBadPort)
{
	EXPECT_EQ(write_port(0, 1, "a", 1), B_BAD_PORT_ID);
	EXPECT_EQ(read_port(-4, nullptr, nullptr, 0), B_BAD_PORT_ID);
	EXPECT_LT(port_count(123456), 0);
	EXPECT_EQ(port_count(123456), B_BAD_PORT_ID);
	EXPECT_EQ(close_port(-1), B_BAD_PORT_ID);
	EXPECT_EQ(delete_port(0), B_BAD_PORT_ID);
	port_info info;
	EXPECT_EQ(get_port_info(99, &info), B_BAD_PORT_ID);
}

TEST(L6_Port, BadArguments)
{
	EXPECT_EQ(create_port(0, "nope"), B_BAD_VALUE);
	EXPECT_EQ(create_port(-1, "nope"), B_BAD_VALUE);
	EXPECT_EQ(create_port(4097, "nope"), B_BAD_VALUE);

	port_id port = create_port(1, nullptr);
	ASSERT_GT(port, 0);
	port_info info;
	ASSERT_EQ(get_port_info(port, &info), B_OK);
	EXPECT_STREQ(info.name, "unnamed port");
	EXPECT_EQ(info.capacity, 1);
	EXPECT_EQ(info.team, getpid());

	char longName[64];
	std::memset(longName, 'n', sizeof(longName) - 1);
	longName[sizeof(longName) - 1] = '\0';
	port_id named = create_port(1, longName);
	ASSERT_GT(named, 0);
	ASSERT_EQ(get_port_info(named, &info), B_OK);
	EXPECT_EQ(std::strlen(info.name), B_OS_NAME_LENGTH - 1);

	EXPECT_EQ(write_port(port, 1, nullptr, 4), B_BAD_VALUE);
	EXPECT_EQ(read_port(port, nullptr, nullptr, 4), B_BAD_VALUE);
	int32 code = 0;
	char byte = 0;
	EXPECT_EQ(read_port_etc(port, &code, &byte, 1, B_RELATIVE_TIMEOUT, -1),
		B_BAD_VALUE);
	char big[1];
	EXPECT_EQ(write_port(port, 1, big, 256 * 1024 + 1), B_BAD_VALUE);

	EXPECT_EQ(_get_port_info(port, nullptr, sizeof(port_info)), B_BAD_VALUE);
	int32 cookie = 0;
	EXPECT_EQ(_get_next_port_info(-1, &cookie, &info, sizeof(info)), B_BAD_VALUE);
	ASSERT_EQ(delete_port(port), B_OK);
	ASSERT_EQ(delete_port(named), B_OK);
}

TEST(L6_Port, SetOwnerAndNextInfo)
{
	port_id kept = create_port(1, "kept");
	port_id dropped = create_port(1, "dropped");
	ASSERT_GT(kept, 0);
	ASSERT_GT(dropped, 0);
	EXPECT_EQ(set_port_owner(kept, getpid()), B_OK);
	EXPECT_EQ(set_port_owner(kept, B_CURRENT_TEAM), B_OK);
	EXPECT_EQ(set_port_owner(kept, getpid() + 1000000), B_NOT_SUPPORTED);
	EXPECT_EQ(set_port_owner(-1, getpid()), B_BAD_PORT_ID);

	ASSERT_EQ(close_port(dropped), B_OK);

	bool sawKept = false;
	bool sawDropped = false;
	int32 cookie = 0;
	port_info info;
	for (;;) {
		status_t status = get_next_port_info(B_CURRENT_TEAM, &cookie, &info);
		if (status != B_OK)
			break;
		if (info.port == kept)
			sawKept = true;
		if (info.port == dropped)
			sawDropped = true;
	}
	EXPECT_TRUE(sawKept);
	EXPECT_FALSE(sawDropped);
	EXPECT_EQ(get_next_port_info(getpid() == 1 ? 2 : 1, &cookie, &info),
		B_BAD_PORT_ID);

	port_message_info messageInfo;
	ASSERT_EQ(write_port(kept, 5, "xy", 2), B_OK);
	ASSERT_EQ(_get_port_message_info_etc(kept, &messageInfo, sizeof(messageInfo),
		B_RELATIVE_TIMEOUT, 0), B_OK);
	EXPECT_EQ(messageInfo.size, 2u);
	EXPECT_EQ(messageInfo.sender_team, getpid());
	EXPECT_EQ(port_count(kept), 1);

	ASSERT_EQ(delete_port(kept), B_OK);
	ASSERT_EQ(delete_port(dropped), B_OK);
}

TEST(L6_Port, EpollReadableWhileQueued)
{
	port_id port = create_port(2, "epoll");
	ASSERT_GT(port, 0);
	int fd = kanso::ipc::PortEpollFd(port);
	ASSERT_GE(fd, 0);

	epoll_event event;
	EXPECT_EQ(epoll_wait(fd, &event, 1, 0), 0);
	ASSERT_EQ(write_port(port, 1, "a", 1), B_OK);
	EXPECT_EQ(epoll_wait(fd, &event, 1, 0), 1);
	ASSERT_EQ(write_port(port, 2, nullptr, 0), B_OK);
	int32 code = 0;
	char byte = 0;
	ASSERT_EQ(read_port(port, &code, &byte, 1), 1);
	EXPECT_EQ(epoll_wait(fd, &event, 1, 0), 1);
	ASSERT_EQ(read_port(port, &code, nullptr, 0), 0);
	EXPECT_EQ(code, 2);
	EXPECT_EQ(epoll_wait(fd, &event, 1, 0), 0);

	ASSERT_EQ(delete_port(port), B_OK);
	EXPECT_EQ(kanso::ipc::PortEpollFd(port), -1);
}

TEST(L6_Port, InterruptWakesReader)
{
	struct sigaction action = {};
	action.sa_handler = OnSigUsr1;
	ASSERT_EQ(sigaction(SIGUSR1, &action, nullptr), 0);

	port_id port = create_port(1, "intr");
	ASSERT_GT(port, 0);
	std::atomic<bool> done{false};
	ssize_t status = B_OK;
	std::thread reader([&] {
		int32 code = 0;
		char byte = 0;
		status = read_port_etc(port, &code, &byte, 1,
			B_RELATIVE_TIMEOUT | B_CAN_INTERRUPT, 3000000);
		done = true;
	});

	auto start = std::chrono::steady_clock::now();
	while (!done.load() && ElapsedMs(start) < 1000) {
		pthread_kill(reader.native_handle(), SIGUSR1);
		std::this_thread::sleep_for(std::chrono::milliseconds(5));
	}
	reader.join();
	EXPECT_TRUE(done.load());
	EXPECT_EQ(status, B_INTERRUPTED);
	ASSERT_EQ(delete_port(port), B_OK);
}

TEST(L6_Port, RealtimeAbsoluteTimeout)
{
	port_id port = create_port(1, "rt");
	ASSERT_GT(port, 0);
	int64_t when = kanso::RealtimeMicros() + 80000;
	auto start = std::chrono::steady_clock::now();
	ssize_t status = port_buffer_size_etc(port, B_ABSOLUTE_REAL_TIME_TIMEOUT, when);
	EXPECT_EQ(status, B_TIMED_OUT);
	EXPECT_GE(ElapsedMs(start), 40);
	EXPECT_LT(ElapsedMs(start), 1000);
	ASSERT_EQ(delete_port(port), B_OK);
}

TEST(L6_Port, EightWritersOneReader)
{
	constexpr int kWriters = 8;
	constexpr int kEach = 100;
	port_id port = create_port(4, "stress");
	ASSERT_GT(port, 0);

	std::atomic<int> failures{0};
	std::vector<std::thread> writers;
	writers.reserve(kWriters);
	for (int writer = 0; writer < kWriters; writer++) {
		writers.emplace_back([&, writer] {
			for (int seq = 0; seq < kEach; seq++) {
				int32 payload[2] = {writer, seq};
				if (write_port(port, writer, payload, sizeof(payload)) != B_OK)
					failures.fetch_add(1);
			}
		});
	}

	int got[kWriters] = {};
	int next[kWriters] = {};
	for (int n = 0; n < kWriters * kEach; n++) {
		int32 code = -1;
		int32 payload[2] = {-1, -1};
		ssize_t bytes = read_port_etc(port, &code, payload, sizeof(payload),
			B_RELATIVE_TIMEOUT, 5000000);
		if (bytes != static_cast<ssize_t>(sizeof(payload))) {
			failures.fetch_add(1);
			break;
		}
		if (code < 0 || code >= kWriters || payload[0] != code) {
			failures.fetch_add(1);
			continue;
		}
		if (payload[1] != next[code])
			failures.fetch_add(1);
		next[code] = payload[1] + 1;
		got[code]++;
	}

	for (std::thread& writer : writers)
		writer.join();
	EXPECT_EQ(failures.load(), 0);
	for (int writer = 0; writer < kWriters; writer++)
		EXPECT_EQ(got[writer], kEach);
	EXPECT_EQ(port_count(port), 0);
	ASSERT_EQ(delete_port(port), B_OK);
}

TEST(L6_Port, SendToPortLocal)
{
	port_id port = create_port(4, "local-send");
	ASSERT_GT(port, 0);
	const char payload[] = "hi";
	ASSERT_EQ(kanso::ipc::SendToPort(::getpid(), port, 9, payload, 2, 0, 0,
		nullptr, 0), B_OK);
	ASSERT_EQ(kanso::ipc::SendToPort(B_CURRENT_TEAM, port, 10, payload, 2, 0, 0,
		nullptr, 0), B_OK);
	ASSERT_EQ(kanso::ipc::SendToPort(-1, port, 11, payload, 2, 0, 0,
		nullptr, 0), B_OK);

	for (int32 codeWant = 9; codeWant <= 11; codeWant++) {
		int32 code = -1;
		char buf[2] = {};
		ASSERT_EQ(read_port(port, &code, buf, sizeof(buf)), 2);
		EXPECT_EQ(code, codeWant);
		EXPECT_EQ(buf[0], 'h');
	}

	for (int n = 0; n < 4; n++) {
		ASSERT_EQ(kanso::ipc::SendToPort(::getpid(), port, 1, payload, 2, 0, 0,
			nullptr, 0), B_OK);
	}
	EXPECT_EQ(kanso::ipc::SendToPort(::getpid(), port, 2, payload, 2,
		B_RELATIVE_TIMEOUT, 0, nullptr, 0), B_WOULD_BLOCK);
	ASSERT_EQ(delete_port(port), B_OK);
	EXPECT_EQ(kanso::ipc::SendToPort(::getpid(), port, 1, nullptr, 0, 0, 0,
		nullptr, 0), B_BAD_PORT_ID);
}

TEST(L6_Port, PublishAndFindLocal)
{
	port_id port = create_port(1, "pub");
	ASSERT_GT(port, 0);
	char name[64];
	std::snprintf(name, sizeof(name), "l6-local-%d", static_cast<int>(::getpid()));

	EXPECT_EQ(find_port("no-such-kanso-service"), B_NAME_NOT_FOUND);
	EXPECT_EQ(kanso_publish_port(port, nullptr), B_BAD_VALUE);
	EXPECT_EQ(kanso_publish_port(port, "a/b"), B_BAD_VALUE);
	ASSERT_EQ(kanso_publish_port(port, name), B_OK);
	EXPECT_EQ(kanso_publish_port(port, name), B_NAME_IN_USE);
	char other[64];
	std::snprintf(other, sizeof(other), "l6-other-%d",
		static_cast<int>(::getpid()));
	ASSERT_EQ(kanso_publish_port(port, other), B_OK);
	EXPECT_EQ(find_port(other), port);
	EXPECT_EQ(kanso_publish_port(port, "l6-third-name"), B_BUSY);

	EXPECT_EQ(find_port(name), port);
	port_info info;
	ASSERT_EQ(_get_port_info(port, &info, sizeof(info)), B_OK);
	EXPECT_EQ(info.team, ::getpid());
	ASSERT_EQ(delete_port(port), B_OK);
	EXPECT_EQ(find_port(name), B_NAME_NOT_FOUND);

	port = create_port(1, "launch");
	ASSERT_GT(port, 0);
	ASSERT_EQ(kanso_publish_port(port, "system:launch_daemon"), B_OK);
	// Owning the name: same rule as libroot launch.cpp, return -1 and do
	// not cache it. A later miss stays B_NAME_NOT_FOUND.
	EXPECT_EQ(BPrivate::get_launch_daemon_port(), -1);
	EXPECT_EQ(find_port("system:launch_daemon"), port);
	ASSERT_EQ(delete_port(port), B_OK);
	EXPECT_EQ(find_port("system:launch_daemon"), B_NAME_NOT_FOUND);
	EXPECT_EQ(BPrivate::get_launch_daemon_port(), B_NAME_NOT_FOUND);
}

TEST(L6_Port, DeadTeamIsBadPort)
{
	pid_t pid = ::fork();
	ASSERT_GE(pid, 0);
	if (pid == 0) {
		::execl("/bin/true", "true", nullptr);
		_exit(127);
	}
	int status = 0;
	ASSERT_EQ(::waitpid(pid, &status, 0), pid);
	ASSERT_TRUE(WIFEXITED(status));
	EXPECT_EQ(kanso::ipc::SendToPort(pid, 1, 1, nullptr, 0, 0, 0, nullptr, 0),
		B_BAD_PORT_ID);
}
