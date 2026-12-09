#include "ConnectionRing.h"

#include <port/Port.h>

#include <OS.h>

#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#include <gtest/gtest.h>

namespace {

void
child_fail(const char* what, status_t error)
{
	fprintf(stderr, "child %s %ld\n", what, static_cast<long>(error));
	_exit(2);
}

int
child_main(int readyWrite)
{
	port_id port = create_port(4, "media-ring-child");
	if (port < 0)
		child_fail("port", port);

	char ready[64];
	int readyLen = snprintf(ready, sizeof(ready), "ready %d %d\n",
		static_cast<int>(getpid()), static_cast<int>(port));
	if (write(readyWrite, ready, static_cast<size_t>(readyLen)) < 0)
		child_fail("ready", B_FROM_POSIX_ERROR(errno));
	close(readyWrite);

	int32 code = 0;
	int fds[4];
	size_t fdCount = 0;
	ssize_t got = renku::ipc::ReadPortWithFds(port, &code, nullptr, 0,
		B_RELATIVE_TIMEOUT, 5000000, fds, 4, &fdCount);
	if (got < 0)
		child_fail("read fds", static_cast<status_t>(got));
	if (code != 'RING' || fdCount != 2)
		child_fail("ring message", B_BAD_VALUE);

	renku::media::ConnectionRing ring;
	status_t error = renku::media::ring_import(fds[0], fds[1], &ring);
	close(fds[0]);
	close(fds[1]);
	if (error != B_OK)
		child_fail("import", error);

	for (int i = 0; i < 4; i++) {
		char payload[16];
		int n = snprintf(payload, sizeof(payload), "buf%d", i);
		error = renku::media::ring_publish(&ring, payload, static_cast<size_t>(n));
		if (error != B_OK)
			child_fail("publish", error);
	}

	got = read_port_etc(port, &code, nullptr, 0, B_RELATIVE_TIMEOUT, 5000000);
	renku::media::ring_close(&ring);
	if (got < 0)
		child_fail("quit", static_cast<status_t>(got));
	_exit(code == 'QUIT' ? 0 : 3);
}

}  // namespace

TEST(MediaRing, ControlAndBuffersAndDeath)
{
	int readyPipe[2];
	ASSERT_EQ(pipe(readyPipe), 0);

	pid_t pid = fork();
	ASSERT_GE(pid, 0);
	if (pid == 0) {
		close(readyPipe[0]);
		child_main(readyPipe[1]);
	}
	close(readyPipe[1]);

	char ready[64];
	memset(ready, 0, sizeof(ready));
	ASSERT_GT(read(readyPipe[0], ready, sizeof(ready) - 1), 0);
	close(readyPipe[0]);
	int childPid = 0;
	int childPort = 0;
	ASSERT_EQ(sscanf(ready, "ready %d %d", &childPid, &childPort), 2);

	renku::media::ConnectionRing ring;
	ASSERT_EQ(renku::media::ring_create(8, 32, &ring), B_OK);
	ASSERT_EQ(renku::media::ring_watch_peer(&ring, pid), B_OK);

	int fds[2] = { ring.memfd, ring.eventfd };
	status_t sent = renku::ipc::SendToPort(childPid, childPort, 'RING',
		nullptr, 0, B_RELATIVE_TIMEOUT, 5000000, fds, 2);
	ASSERT_EQ(sent, B_OK);

	for (int i = 0; i < 4; i++) {
		char payload[16];
		memset(payload, 0, sizeof(payload));
		size_t size = 0;
		ASSERT_EQ(renku::media::ring_consume(&ring, payload, sizeof(payload),
			&size, 2000000), B_OK);
		char expect[16];
		int n = snprintf(expect, sizeof(expect), "buf%d", i);
		ASSERT_EQ(size, static_cast<size_t>(n));
		ASSERT_STREQ(payload, expect);
	}

	renku::media::ConnectionRing local;
	ASSERT_EQ(renku::media::ring_create(2, 4, &local), B_OK);
	ASSERT_EQ(renku::media::ring_publish(&local, "aa", 2), B_OK);
	ASSERT_EQ(renku::media::ring_publish(&local, "bb", 2), B_OK);
	EXPECT_EQ(renku::media::ring_publish(&local, "cc", 2), B_WOULD_BLOCK);
	renku::media::ring_close(&local);

	sent = renku::ipc::SendToPort(childPid, childPort, 'QUIT', nullptr, 0,
		B_RELATIVE_TIMEOUT, 5000000, nullptr, 0);
	ASSERT_EQ(sent, B_OK);

	int status = 0;
	ASSERT_EQ(waitpid(pid, &status, 0), pid);
	ASSERT_TRUE(WIFEXITED(status));
	ASSERT_EQ(WEXITSTATUS(status), 0);

	size_t size = 99;
	EXPECT_EQ(renku::media::ring_consume(&ring, nullptr, 0, &size, 1000000),
		B_CANCELED);
	renku::media::ring_close(&ring);
}
