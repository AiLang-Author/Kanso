#include "core/tests/TestPaths.h"
#include "port/Port.h"

#include <Message.h>
#include <MessagePrivate.h>
#include <Messenger.h>
#include <MessengerPrivate.h>
#include <OS.h>

#include <poll.h>
#include <sys/wait.h>
#include <unistd.h>

#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <string>
#include <thread>
#include <vector>

#include <gtest/gtest.h>

namespace {

constexpr bigtime_t kTimeout = 3000000;

class LineReader {
public:
	explicit LineReader(int fd)
		: fFd(fd)
	{
	}

	bool Next(std::string* line, int timeoutMs)
	{
		auto deadline = std::chrono::steady_clock::now()
			+ std::chrono::milliseconds(timeoutMs);
		for (;;) {
			auto pos = fPending.find('\n');
			if (pos != std::string::npos) {
				*line = fPending.substr(0, pos);
				fPending.erase(0, pos + 1);
				return true;
			}
			int left = static_cast<int>(std::chrono::duration_cast<
				std::chrono::milliseconds>(deadline - std::chrono::steady_clock::now())
				.count());
			if (left < 0)
				return false;
			pollfd pfd;
			pfd.fd = fFd;
			pfd.events = POLLIN;
			pfd.revents = 0;
			int pr = ::poll(&pfd, 1, left);
			if (pr <= 0)
				return false;
			char buf[256];
			ssize_t n = ::read(fFd, buf, sizeof(buf));
			if (n <= 0)
				return false;
			fPending.append(buf, buf + n);
		}
	}

private:
	int fFd;
	std::string fPending;
};

struct Child {
	pid_t pid = -1;
	int stdoutFd = -1;

	~Child()
	{
		if (stdoutFd >= 0)
			::close(stdoutFd);
		if (pid > 0) {
			int status = 0;
			::waitpid(pid, &status, 0);
		}
	}
};

bool
Spawn(const char* mode, const char* arg2, const char* arg3, Child* child)
{
	// Built before fork(): the child must not allocate before execl.
	static const std::string helper = TestPath(L6_IPC_HELPER);
	int pipes[2];
	if (::pipe(pipes) != 0)
		return false;
	pid_t pid = ::fork();
	if (pid < 0) {
		::close(pipes[0]);
		::close(pipes[1]);
		return false;
	}
	if (pid == 0) {
		::dup2(pipes[1], STDOUT_FILENO);
		::close(pipes[0]);
		::close(pipes[1]);
		if (arg3 != nullptr)
			::execl(helper.c_str(), helper.c_str(), mode, arg2, arg3, nullptr);
		else
			::execl(helper.c_str(), helper.c_str(), mode, arg2, nullptr);
		_exit(127);
	}
	::close(pipes[1]);
	child->pid = pid;
	child->stdoutFd = pipes[0];
	return true;
}

std::string
IdString(int value)
{
	return std::to_string(value);
}

}  // namespace

TEST(L6_Ipc, MessageRoundTripAndMemfd)
{
	BMessage::Private::StaticInit();
	port_id mine = create_port(8, "l6-parent");
	ASSERT_GT(mine, 0);

	std::atomic<int> pings{0};
	std::atomic<bool> stop{false};
	std::thread reader([&] {
		while (!stop.load() && pings.load() < 1) {
			ssize_t size = port_buffer_size_etc(mine, B_RELATIVE_TIMEOUT, 200000);
			if (size == B_TIMED_OUT || size == B_WOULD_BLOCK || size == B_INTERRUPTED)
				continue;
			if (size < 0)
				break;
			std::vector<char> buf(static_cast<size_t>(size > 0 ? size : 1));
			int32 code = 0;
			ssize_t got = read_port(mine, &code, buf.data(), static_cast<size_t>(size));
			if (got <= 0)
				continue;
			BMessage message;
			if (message.Unflatten(buf.data(), got) != B_OK)
				continue;
			if (message.what != 'PING')
				continue;
			BMessage reply('ACK1');
			reply.AddInt32("from", 1);
			BMessenger none;
			message.SendReply(&reply, none, kTimeout);
			pings.fetch_add(1);
		}
	});

	std::string team = IdString(static_cast<int>(::getpid()));
	std::string port = IdString(static_cast<int>(mine));
	Child child;
	ASSERT_TRUE(Spawn("peer", team.c_str(), port.c_str(), &child));
	LineReader lines(child.stdoutFd);

	std::string ready;
	ASSERT_TRUE(lines.Next(&ready, 5000)) << ready;
	int childPid = 0;
	int childPort = 0;
	ASSERT_EQ(std::sscanf(ready.c_str(), "ready %d %d", &childPid, &childPort), 2);
	ASSERT_GT(childPort, 0);

	BMessenger remote;
	BMessenger::Private(remote).SetTo(childPid, childPort, B_PREFERRED_TOKEN);
	BMessage ping('PING');
	BMessage pingReply;
	status_t status = remote.SendMessage(&ping, &pingReply, kTimeout, kTimeout);
	EXPECT_EQ(status, B_OK);
	EXPECT_EQ(pingReply.what, static_cast<uint32>('ACK1'));

	std::vector<char> blob(50 * 1024);
	blob.front() = 'A';
	blob.back() = 'Z';
	for (size_t i = 1; i + 1 < blob.size(); i++)
		blob[i] = static_cast<char>('a' + (i % 26));
	BMessage big('BIG!');
	ASSERT_EQ(big.AddData("blob", B_RAW_TYPE, blob.data(),
		static_cast<ssize_t>(blob.size())), B_OK);
	BMessage bigReply;
	status = remote.SendMessage(&big, &bigReply, kTimeout, kTimeout);
	EXPECT_EQ(status, B_OK);
	EXPECT_EQ(bigReply.what, static_cast<uint32>('ACKB'));

	std::string pingLine;
	std::string bigLine;
	ASSERT_TRUE(lines.Next(&pingLine, 5000)) << pingLine;
	ASSERT_TRUE(lines.Next(&bigLine, 5000)) << bigLine;
	int pingStatus = 0;
	unsigned pingWhat = 0;
	int bigFlag = 0;
	EXPECT_EQ(std::sscanf(pingLine.c_str(), "child_ping %d %u", &pingStatus, &pingWhat), 2);
	EXPECT_EQ(pingStatus, static_cast<int>(B_OK));
	EXPECT_EQ(pingWhat, static_cast<unsigned>('ACK1'));
	EXPECT_EQ(std::sscanf(bigLine.c_str(), "child_big %d", &bigFlag), 1);
	EXPECT_EQ(bigFlag, 1);

	stop.store(true);
	write_port(mine, 0, nullptr, 0);
	reader.join();
	delete_port(mine);

	int waitStatus = 0;
	ASSERT_EQ(::waitpid(child.pid, &waitStatus, 0), child.pid);
	child.pid = -1;
	EXPECT_TRUE(WIFEXITED(waitStatus));
	EXPECT_EQ(WEXITSTATUS(waitStatus), 0);
}

TEST(L6_Ipc, FindPortPublishedName)
{
	port_id port = create_port(1, "l6-svc");
	ASSERT_GT(port, 0);
	std::string name = "l6-svc-" + IdString(static_cast<int>(::getpid()));
	ASSERT_EQ(kanso_publish_port(port, name.c_str()), B_OK);

	Child child;
	ASSERT_TRUE(Spawn("find", name.c_str(), nullptr, &child));
	LineReader lines(child.stdoutFd);
	std::string found;
	ASSERT_TRUE(lines.Next(&found, 5000)) << found;
	int id = 0;
	int status = 0;
	int team = 0;
	ASSERT_EQ(std::sscanf(found.c_str(), "found %d %d %d", &id, &status, &team), 3);
	EXPECT_EQ(id, static_cast<int>(port));
	EXPECT_EQ(status, static_cast<int>(B_OK));
	EXPECT_EQ(team, static_cast<int>(::getpid()));

	int waitStatus = 0;
	ASSERT_EQ(::waitpid(child.pid, &waitStatus, 0), child.pid);
	child.pid = -1;
	EXPECT_TRUE(WIFEXITED(waitStatus));
	EXPECT_EQ(WEXITSTATUS(waitStatus), 0);
	delete_port(port);
}

TEST(L6_Ipc, OtherUidRejected)
{
	port_id port = create_port(1, "l6-uid");
	ASSERT_GT(port, 0);
	std::string team = IdString(static_cast<int>(::getpid()));
	std::string id = IdString(static_cast<int>(port));
	Child child;
	ASSERT_TRUE(Spawn("uid", team.c_str(), id.c_str(), &child));
	LineReader lines(child.stdoutFd);
	std::string line;
	ASSERT_TRUE(lines.Next(&line, 5000)) << line;

	int waitStatus = 0;
	ASSERT_EQ(::waitpid(child.pid, &waitStatus, 0), child.pid);
	child.pid = -1;

	if (line == "uid_send skip") {
		delete_port(port);
		GTEST_SKIP() << "seteuid(65534) failed; not root-capable, other-uid rejection not tested";
	}

	// A rejected accept can still let the first sendmsg return B_OK. The
	// message must not land in the queue.
	EXPECT_EQ(port_count(port), 0);
	delete_port(port);
}
