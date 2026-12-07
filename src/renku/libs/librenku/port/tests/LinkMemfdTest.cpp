#include "core/tests/TestPaths.h"
#include "core/tests/TestTime.h"

#include <LinkReceiver.h>
#include <LinkSender.h>
#include <ServerMemoryAllocator.h>

#include <OS.h>

#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include <dirent.h>
#include <fcntl.h>
#include <poll.h>
#include <sys/mman.h>
#include <sys/syscall.h>
#include <sys/wait.h>
#include <unistd.h>

#include <gtest/gtest.h>

#ifndef MFD_CLOEXEC
#define MFD_CLOEXEC 0x0001U
#endif

namespace {

int
CountFds()
{
	DIR* dir = ::opendir("/proc/self/fd");
	if (dir == nullptr)
		return -1;
	int self = ::dirfd(dir);
	int count = 0;
	while (dirent* ent = ::readdir(dir)) {
		if (ent->d_name[0] == '.')
			continue;
		int fd = std::atoi(ent->d_name);
		if (fd == self)
			continue;
		count++;
	}
	::closedir(dir);
	return count;
}

void
Fill(std::vector<uint8_t>* buf)
{
	for (size_t i = 0; i < buf->size(); i++)
		(*buf)[i] = static_cast<uint8_t>(i * 131u + 17u);
}

struct Child {
	pid_t pid = -1;
	int stdoutFd = -1;
	int stdinFd = -1;

	~Child()
	{
		if (stdoutFd >= 0)
			::close(stdoutFd);
		if (stdinFd >= 0)
			::close(stdinFd);
		if (pid > 0) {
			int status = 0;
			::waitpid(pid, &status, 0);
		}
	}
};

bool
Spawn(const char* mode, const char* arg2, const char* arg3, bool withStdin,
	Child* child)
{
	static const std::string helper = TestPath(L6_LINK_HELPER);
	int outPipe[2];
	int inPipe[2] = {-1, -1};
	if (::pipe(outPipe) != 0)
		return false;
	if (withStdin && ::pipe(inPipe) != 0) {
		::close(outPipe[0]);
		::close(outPipe[1]);
		return false;
	}
	pid_t pid = ::fork();
	if (pid < 0) {
		::close(outPipe[0]);
		::close(outPipe[1]);
		if (withStdin) {
			::close(inPipe[0]);
			::close(inPipe[1]);
		}
		return false;
	}
	if (pid == 0) {
		::dup2(outPipe[1], STDOUT_FILENO);
		::close(outPipe[0]);
		::close(outPipe[1]);
		if (withStdin) {
			::dup2(inPipe[0], STDIN_FILENO);
			::close(inPipe[0]);
			::close(inPipe[1]);
		}
		::execl(helper.c_str(), helper.c_str(), mode, arg2, arg3, nullptr);
		_exit(127);
	}
	::close(outPipe[1]);
	if (withStdin)
		::close(inPipe[0]);
	child->pid = pid;
	child->stdoutFd = outPipe[0];
	child->stdinFd = withStdin ? inPipe[1] : -1;
	return true;
}

bool
ReadLine(int fd, std::string* line, int timeoutMs)
{
	auto deadline = std::chrono::steady_clock::now()
		+ std::chrono::milliseconds(timeoutMs);
	std::string pending;
	for (;;) {
		auto pos = pending.find('\n');
		if (pos != std::string::npos) {
			*line = pending.substr(0, pos);
			return true;
		}
		int left = static_cast<int>(std::chrono::duration_cast<
			std::chrono::milliseconds>(deadline - std::chrono::steady_clock::now())
			.count());
		if (left < 0)
			return false;
		pollfd pfd;
		pfd.fd = fd;
		pfd.events = POLLIN;
		pfd.revents = 0;
		if (::poll(&pfd, 1, left) <= 0)
			return false;
		char buf[256];
		ssize_t n = ::read(fd, buf, sizeof(buf));
		if (n <= 0)
			return false;
		pending.append(buf, buf + n);
	}
}

void
ExpectRoundTrip(BPrivate::LinkSender& sender, BPrivate::LinkReceiver& receiver,
	int32 code, size_t size)
{
	std::vector<uint8_t> in(size);
	Fill(&in);
	if (sender.StartMessage(code) != B_OK || sender.Attach(in.data(), in.size()) != B_OK
		|| sender.Flush() != B_OK) {
		ADD_FAILURE() << "send " << size;
		return;
	}

	int32 got = 0;
	bigtime_t timeout = static_cast<bigtime_t>(ScaledMillis(2000)) * 1000;
	if (receiver.GetNextMessage(got, timeout) != B_OK) {
		ADD_FAILURE() << "recv " << size;
		return;
	}
	EXPECT_EQ(got, code);
	std::vector<uint8_t> out(size);
	if (receiver.Read(out.data(), static_cast<ssize_t>(out.size())) != B_OK) {
		ADD_FAILURE() << "read " << size;
		return;
	}
	EXPECT_EQ(in, out);
}

}  // namespace

TEST(L6_LinkMemfd, SameProcessSizes)
{
	port_id port = create_port(8, "l6-link-local");
	ASSERT_GT(port, 0);
	BPrivate::LinkSender sender(port);
	BPrivate::LinkReceiver receiver(port);
	ExpectRoundTrip(sender, receiver, 'S', 10);
	ExpectRoundTrip(sender, receiver, 'M', 40 * 1024);
	ExpectRoundTrip(sender, receiver, 'L', 4 * 1024 * 1024);
	delete_port(port);
}

TEST(L6_LinkMemfd, NoFdLeakAfter1000LargeSends)
{
	port_id port = create_port(8, "l6-link-leak");
	ASSERT_GT(port, 0);
	BPrivate::LinkSender sender(port);
	BPrivate::LinkReceiver receiver(port);
	const size_t size = 65536;
	std::vector<uint8_t> in(size, 0x5a);
	std::vector<uint8_t> out(size);
	int before = CountFds();
	ASSERT_GE(before, 0);
	for (int i = 0; i < 1000; i++) {
		ASSERT_EQ(sender.StartMessage('L'), B_OK);
		ASSERT_EQ(sender.Attach(in.data(), in.size()), B_OK);
		ASSERT_EQ(sender.Flush(), B_OK);
		int32 code = 0;
		ASSERT_EQ(receiver.GetNextMessage(code, 2000000), B_OK);
		ASSERT_EQ(receiver.Read(out.data(), static_cast<ssize_t>(out.size())), B_OK);
	}
	EXPECT_EQ(out, in);
	int after = CountFds();
	EXPECT_EQ(after, before);
	delete_port(port);
}

TEST(L6_LinkMemfd, ForkedPeerSizes)
{
	port_id port = create_port(8, "l6-link-peer");
	ASSERT_GT(port, 0);
	std::string team = std::to_string(static_cast<int>(::getpid()));
	std::string portText = std::to_string(static_cast<int>(port));
	Child child;
	ASSERT_TRUE(Spawn("attach", team.c_str(), portText.c_str(), false, &child));
	std::string line;
	ASSERT_TRUE(ReadLine(child.stdoutFd, &line, ScaledMillis(10000))) << line;
	EXPECT_EQ(line, "sent");

	BPrivate::LinkReceiver receiver(port);
	bigtime_t timeout = static_cast<bigtime_t>(ScaledMillis(2000)) * 1000;
	const size_t sizes[] = {10, 40 * 1024, 4 * 1024 * 1024};
	const int32 codes[] = {'S', 'M', 'L'};
	for (int i = 0; i < 3; i++) {
		int32 code = 0;
		ASSERT_EQ(receiver.GetNextMessage(code, timeout), B_OK);
		EXPECT_EQ(code, codes[i]);
		std::vector<uint8_t> out(sizes[i]);
		ASSERT_EQ(receiver.Read(out.data(), static_cast<ssize_t>(out.size())), B_OK);
		std::vector<uint8_t> expect(sizes[i]);
		Fill(&expect);
		EXPECT_EQ(out, expect);
	}
	delete_port(port);
}

TEST(L6_LinkMemfd, SenderDiesWithoutFlush)
{
	port_id port = create_port(4, "l6-link-die");
	ASSERT_GT(port, 0);
	std::string team = std::to_string(static_cast<int>(::getpid()));
	std::string portText = std::to_string(static_cast<int>(port));
	Child child;
	ASSERT_TRUE(Spawn("die", team.c_str(), portText.c_str(), false, &child));
	std::string line;
	ASSERT_TRUE(ReadLine(child.stdoutFd, &line, ScaledMillis(5000))) << line;
	EXPECT_EQ(line, "started");

	BPrivate::LinkReceiver receiver(port);
	int32 code = 0;
	bigtime_t timeout = static_cast<bigtime_t>(ScaledMillis(500)) * 1000;
	status_t status = receiver.GetNextMessage(code, timeout);
	EXPECT_LT(status, B_OK);
	delete_port(port);
}

TEST(L6_LinkMemfd, SharedChunkVisibleToServer)
{
	port_id port = create_port(4, "l6-link-chunk");
	ASSERT_GT(port, 0);
	std::string team = std::to_string(static_cast<int>(::getpid()));
	std::string portText = std::to_string(static_cast<int>(port));
	Child child;
	ASSERT_TRUE(Spawn("chunk", team.c_str(), portText.c_str(), true, &child));
	std::string line;
	ASSERT_TRUE(ReadLine(child.stdoutFd, &line, ScaledMillis(5000))) << line;
	EXPECT_EQ(line, "sent");

	BPrivate::LinkReceiver receiver(port);
	int32 code = 0;
	bigtime_t timeout = static_cast<bigtime_t>(ScaledMillis(2000)) * 1000;
	ASSERT_EQ(receiver.GetNextMessage(code, timeout), B_OK);
	EXPECT_EQ(code, 'CHNK');
	uint32 id = 0;
	uint32 size = 0;
	ASSERT_EQ(receiver.Read(&id), B_OK);
	ASSERT_EQ(receiver.Read(&size), B_OK);
	int fd = -1;
	ASSERT_EQ(receiver.ReadFile(&fd), B_OK);
	ASSERT_EQ(id, 1u);
	ASSERT_EQ(size, 4096u);

	void* mapped = ::mmap(nullptr, size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
	ASSERT_NE(mapped, MAP_FAILED);
	EXPECT_EQ(static_cast<uint8_t*>(mapped)[0], 0x11);
	static_cast<uint8_t*>(mapped)[0] = 0x22;
	char go = 'g';
	ASSERT_EQ(::write(child.stdinFd, &go, 1), 1);
	ASSERT_TRUE(ReadLine(child.stdoutFd, &line, ScaledMillis(5000))) << line;
	EXPECT_EQ(line, "saw 34");
	::munmap(mapped, size);
	::close(fd);
	delete_port(port);
}

TEST(L6_LinkMemfd, AddChunkImportsSharedFd)
{
	int fd = static_cast<int>(::syscall(SYS_memfd_create, "l6-import", MFD_CLOEXEC));
	ASSERT_GE(fd, 0);
	ASSERT_EQ(::ftruncate(fd, 4096), 0);
	void* server = ::mmap(nullptr, 4096, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
	ASSERT_NE(server, MAP_FAILED);
	std::memset(server, 0x11, 4096);

	BPrivate::ServerMemoryAllocator allocator;
	area_id local = -1;
	uint8* base = nullptr;
	int duped = ::fcntl(fd, F_DUPFD_CLOEXEC, 0);
	ASSERT_GE(duped, 0);
	ASSERT_EQ(allocator.AddChunk(7, duped, 4096, false, local, base), B_OK);
	ASSERT_GE(local, 0);
	ASSERT_NE(base, nullptr);
	EXPECT_EQ(base[0], 0x11);
	base[0] = 0x44;
	EXPECT_EQ(static_cast<uint8_t*>(server)[0], 0x44);

	area_id again = -1;
	uint8* againBase = nullptr;
	int duped2 = ::fcntl(fd, F_DUPFD_CLOEXEC, 0);
	ASSERT_GE(duped2, 0);
	ASSERT_EQ(allocator.AddChunk(7, duped2, 4096, false, again, againBase), B_OK);
	EXPECT_EQ(again, local);
	EXPECT_EQ(againBase, base);
	allocator.RemoveChunk(7);
	allocator.RemoveChunk(7);
	::munmap(server, 4096);
	::close(fd);
}
