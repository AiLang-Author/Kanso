#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif

#include "ActiveProcessInfo.h"
#include "Shell.h"
#include "ShellParameters.h"

#include <gtest/gtest.h>

#include <string>

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <poll.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>

#include <OS.h>


namespace {

std::string
ReadUntil(Shell& shell, const char* needle)
{
	std::string got;
	char buffer[256];
	while (got.find(needle) == std::string::npos && got.size() < 4096) {
		struct pollfd pfd;
		pfd.fd = shell.FD();
		pfd.events = POLLIN;
		pfd.revents = 0;
		int ready = poll(&pfd, 1, 2000);
		if (ready <= 0)
			break;
		ssize_t n = shell.Read(buffer, sizeof(buffer));
		if (n <= 0)
			break;
		got.append(buffer, buffer + n);
	}
	return got;
}

}  // namespace


TEST(TERM_Shell, EchoHello)
{
	const char* argv[] = {"/bin/echo", "hello", NULL};
	ShellParameters parameters(2, argv);
	Shell shell;
	ASSERT_EQ(shell.Open(24, 80, parameters), B_OK);
	std::string got = ReadUntil(shell, "hello");
	EXPECT_NE(got.find("hello"), std::string::npos) << got;
}


TEST(TERM_Shell, WindowSize)
{
	const char* argv[] = {"/bin/sleep", "30", NULL};
	ShellParameters parameters(2, argv);
	Shell shell;
	ASSERT_EQ(shell.Open(24, 80, parameters), B_OK);
	ASSERT_EQ(shell.UpdateWindowSize(40, 120), B_OK);

	struct winsize size;
	memset(&size, 0, sizeof(size));
	ASSERT_EQ(ioctl(shell.FD(), TIOCGWINSZ, &size), 0);
	EXPECT_EQ(size.ws_row, 40);
	EXPECT_EQ(size.ws_col, 120);

	ASSERT_NE(shell.TTYName(), nullptr);
	int slave = open(shell.TTYName(), O_RDWR | O_NOCTTY | O_CLOEXEC);
	ASSERT_GE(slave, 0);
	memset(&size, 0, sizeof(size));
	ASSERT_EQ(ioctl(slave, TIOCGWINSZ, &size), 0);
	EXPECT_EQ(size.ws_row, 40);
	EXPECT_EQ(size.ws_col, 120);
	close(slave);
}


TEST(TERM_Shell, ForegroundProcess)
{
	const char* argv[] = {"/bin/bash", "--noprofile", "--norc", NULL};
	ShellParameters parameters(3, argv, "/tmp");
	Shell shell;
	ASSERT_EQ(shell.Open(24, 80, parameters), B_OK);

	ActiveProcessInfo info;
	ASSERT_TRUE(shell.GetActiveProcessInfo(info));
	EXPECT_NE(info.Name().FindFirst("bash"), B_ERROR);

	char resolved[PATH_MAX];
	ASSERT_NE(realpath("/tmp", resolved), nullptr);
	EXPECT_STREQ(info.CurrentDirectory().String(), resolved);
}
