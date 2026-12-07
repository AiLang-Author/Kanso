#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif

/*
 * Copyright 2007-2013, Haiku, Inc. All rights reserved.
 * Copyright (c) 2003-4 Kian Duffy <myob@users.sourceforge.net>
 * Copyright (c) 2004 Daniel Furrer <assimil8or@users.sourceforge.net>
 * Parts Copyright (C) 1998,99 Kazuho Okui and Takashi Murai.
 *
 * Distributed under the terms of the MIT license.
 *
 * Authors:
 *		Kian Duffy, myob@users.sourceforge.net
 *		Daniel Furrer, assimil8or@users.sourceforge.net
 *		Siarzhuk Zharski, zharik@gmx.li
 */


#include "Shell.h"

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <new>
#include <pwd.h>
#include <signal.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <sys/ioctl.h>
#include <sys/wait.h>
#include <termios.h>
#include <unistd.h>

#include <OS.h>

#include "ActiveProcessInfo.h"
#include "ShellParameters.h"
#include "TermConst.h"
#include "TermParse.h"


#ifndef CEOF
#define CEOF ('D'&037)
#endif
#ifndef CSUSP
#define CSUSP ('Z'&037)
#endif
#ifndef CQUIT
#define CQUIT ('\\'&037)
#endif
#ifndef CEOL
#define CEOL 0
#endif
#ifndef CSTOP
#define CSTOP ('Q'&037)
#endif
#ifndef CSTART
#define CSTART ('S'&037)
#endif
#ifndef CSWTCH
#define CSWTCH 0
#endif

// TODO: should extract from /etc/passwd instead???
const char *kDefaultShell = "/bin/sh";
const char *kColorTerminalType = "truecolor";
const char *kTerminalType = "xterm-256color";


struct SpawnError {
	int		code;
	char	message[96];
};


static void
FailSpawn(int errorFd, int code, const char* message)
{
	SpawnError error;
	error.code = code;
	snprintf(error.message, sizeof(error.message), "%s", message);
	ssize_t written = write(errorFd, &error, sizeof(error));
	(void)written;
	_exit(127);
}


Shell::Shell()
	:
	fFd(-1),
	fProcessID(-1),
	fTermParse(NULL),
	fAttached(false),
	fTtyName()
{
}


Shell::~Shell()
{
	Close();
}


status_t
Shell::Open(int row, int col, const ShellParameters& parameters)
{
	if (fFd >= 0)
		return B_ERROR;

	status_t status = _Spawn(row, col, parameters);
	if (status < B_OK)
		return status;

	fTermParse = new (std::nothrow) TermParse(fFd);
	if (fTermParse == NULL) {
		Close();
		return B_NO_MEMORY;
	}

	return B_OK;
}


void
Shell::Close()
{
	delete fTermParse;
	fTermParse = NULL;

	if (fFd >= 0) {
		close(fFd);
		pid_t processId = fShellInfo.ProcessID();
		kill(-processId, SIGHUP);
		fShellInfo.SetProcessID(-1);
		int status;
		while (waitpid(processId, &status, 0) < 0 && errno == EINTR)
			;
		fFd = -1;
	}
	fTtyName[0] = '\0';
}


const char *
Shell::TTYName() const
{
	if (fTtyName[0] == '\0')
		return NULL;
	return fTtyName;
}


ssize_t
Shell::Read(void *buffer, size_t numBytes) const
{
	if (fFd < 0)
		return B_NO_INIT;

	return read(fFd, buffer, numBytes);
}


ssize_t
Shell::Write(const void *buffer, size_t numBytes)
{
	if (fFd < 0)
		return B_NO_INIT;

	return write(fFd, buffer, numBytes);
}


status_t
Shell::UpdateWindowSize(int rows, int columns)
{
	struct winsize winSize;
	memset(&winSize, 0, sizeof(winSize));
	winSize.ws_row = rows;
	winSize.ws_col = columns;
	if (ioctl(fFd, TIOCSWINSZ, &winSize) != 0)
		return B_FROM_POSIX_ERROR(errno);
	return B_OK;
}


status_t
Shell::GetAttr(struct termios &attr) const
{
	if (tcgetattr(fFd, &attr) < 0)
		return B_FROM_POSIX_ERROR(errno);
	return B_OK;
}


status_t
Shell::SetAttr(const struct termios &attr)
{
	if (tcsetattr(fFd, TCSANOW, &attr) < 0)
		return B_FROM_POSIX_ERROR(errno);
	return B_OK;
}


int
Shell::FD() const
{
	return fFd;
}


bool
Shell::HasActiveProcesses() const
{
	pid_t running = tcgetpgrp(fFd);
	if (running == fShellInfo.ProcessID() || running == -1)
		return false;

	return true;
}


static bool
ReadProcFile(const char* path, char* buffer, size_t bufferSize, ssize_t& _length)
{
	int fd = open(path, O_RDONLY | O_CLOEXEC);
	if (fd < 0)
		return false;
	ssize_t length = read(fd, buffer, bufferSize - 1);
	int saved = errno;
	close(fd);
	errno = saved;
	if (length < 0)
		return false;
	buffer[length] = '\0';
	_length = length;
	return true;
}


bool
Shell::GetActiveProcessInfo(ActiveProcessInfo& _info) const
{
	_info.Unset();

	// Foreground process group of the pty. Its leader's pid is the pgrp.
	pid_t process = tcgetpgrp(fFd);
	if (process < 0)
		return false;

	char path[64];
	char cmdline[4096];
	ssize_t length = 0;
	snprintf(path, sizeof(path), "/proc/%d/cmdline", (int)process);
	if (!ReadProcFile(path, cmdline, sizeof(cmdline), length) || length == 0) {
		snprintf(path, sizeof(path), "/proc/%d/comm", (int)process);
		if (!ReadProcFile(path, cmdline, sizeof(cmdline), length) || length == 0)
			return false;
		if (cmdline[length - 1] == '\n')
			cmdline[length - 1] = '\0';
	}

	const char* name = cmdline;
	for (const char* scan = cmdline; *scan != '\0'; scan++) {
		if (*scan == '/')
			name = scan + 1;
	}
	if (name[0] == '\0')
		return false;

	snprintf(path, sizeof(path), "/proc/%d/cwd", (int)process);
	char cwd[PATH_MAX];
	ssize_t cwdLength = readlink(path, cwd, sizeof(cwd) - 1);
	if (cwdLength < 0)
		return false;
	cwd[cwdLength] = '\0';

	_info.SetTo(process, name, cwd);
	return true;
}


static void
initialize_termios(struct termios &tio)
{
	/*
	 * Set Terminal interface.
	 */

	tio.c_line = 0;
	tio.c_lflag |= ECHOE;

	/* input: nl->nl, cr->nl */
	tio.c_iflag &= ~(INLCR|IGNCR);
	tio.c_iflag |= ICRNL;
	tio.c_iflag &= ~ISTRIP;

	/* output: cr->cr, nl in not retrun, no delays, ln->cr/ln */
	tio.c_oflag &= ~(OCRNL|ONLRET|NLDLY|CRDLY|TABDLY|BSDLY|VTDLY|FFDLY);
	tio.c_oflag |= ONLCR;
	tio.c_oflag |= OPOST;

	/* baud rate is 19200 (equal beterm) */
	tio.c_cflag &= ~(CBAUD);
	tio.c_cflag |= B19200;

	tio.c_cflag &= ~CSIZE;
	tio.c_cflag |= CS8;
	tio.c_cflag |= CREAD;

	tio.c_cflag |= HUPCL;
	tio.c_iflag &= ~(IGNBRK|BRKINT);

	/*
	 * enable signals, canonical processing (erase, kill, etc), echo.
	*/
	tio.c_lflag |= ISIG|ICANON|ECHO|ECHOE|ECHONL;
	tio.c_lflag &= ~(ECHOK | IEXTEN);

	/* set control characters. */
	tio.c_cc[VINTR]  = 'C' & 0x1f;	/* '^C'	*/
	tio.c_cc[VQUIT]  = CQUIT;		/* '^\'	*/
	tio.c_cc[VERASE] = 0x7f;		/* '^?'	*/
	tio.c_cc[VKILL]  = 'U' & 0x1f;	/* '^U'	*/
	tio.c_cc[VEOF]   = CEOF;		/* '^D' */
	tio.c_cc[VEOL]   = CEOL;		/* '^@' */
	tio.c_cc[VMIN]   = 4;
	tio.c_cc[VTIME]  = 0;
	tio.c_cc[VEOL2]  = CEOL;		/* '^@' */
	tio.c_cc[VSTART] = CSTART;		/* '^S' */
	tio.c_cc[VSTOP]  = CSTOP;		/* '^Q' */
	tio.c_cc[VSUSP]  = CSUSP;		/* '^Z' */
	// Linux names this VSWTC; Haiku's VSWTCH is the same slot.
	tio.c_cc[VSWTC] = CSWTCH;
}


status_t
Shell::_Spawn(int row, int col, const ShellParameters& parameters)
{
	const char** argv = (const char**)parameters.Arguments();
	int argc = parameters.ArgumentCount();
	const char* defaultArgs[3] = {kDefaultShell, "-l", NULL};
	struct passwd passwdStruct;
	struct passwd *passwdResult;
	char stringBuffer[256];

	if (argv == NULL || argc == 0) {
		if (getpwuid_r(getuid(), &passwdStruct, stringBuffer,
				sizeof(stringBuffer), &passwdResult) == 0
			&& passwdResult != NULL) {
			defaultArgs[0] = passwdStruct.pw_shell;
		}

		argv = defaultArgs;
		argc = 2;

		fShellInfo.SetDefaultShell(true);
	} else
		fShellInfo.SetDefaultShell(false);

	fShellInfo.SetEncoding(parameters.Encoding());

	signal(SIGTTOU, SIG_IGN);

	int master = posix_openpt(O_RDWR | O_NOCTTY | O_CLOEXEC);
	if (master < 0) {
		fprintf(stderr, "Didn't find any available pseudo ttys.\n");
		return B_FROM_POSIX_ERROR(errno);
	}

	fTtyName[0] = '\0';
	if (grantpt(master) != 0 || unlockpt(master) != 0
		|| ptsname_r(master, fTtyName, sizeof(fTtyName)) != 0) {
		int saved = errno;
		close(master);
		fTtyName[0] = '\0';
		fprintf(stderr, "Failed to init pseudo tty.\n");
		return B_FROM_POSIX_ERROR(saved);
	}

	struct winsize winSize;
	memset(&winSize, 0, sizeof(winSize));
	winSize.ws_row = row;
	winSize.ws_col = col;
	if (ioctl(master, TIOCSWINSZ, &winSize) != 0) {
		int saved = errno;
		close(master);
		return B_FROM_POSIX_ERROR(saved);
	}

	// CLOEXEC: success is EOF after exec; a SpawnError write is failure.
	int errorPipe[2];
	if (pipe2(errorPipe, O_CLOEXEC) != 0) {
		int saved = errno;
		close(master);
		return B_FROM_POSIX_ERROR(saved);
	}

	fShellInfo.SetProcessID(fork());
	if (fShellInfo.ProcessID() < 0) {
		int saved = errno;
		close(errorPipe[0]);
		close(errorPipe[1]);
		close(master);
		return B_FROM_POSIX_ERROR(saved);
	}

	if (fShellInfo.ProcessID() == 0) {
		close(master);
		close(errorPipe[0]);

		if (setsid() < 0)
			FailSpawn(errorPipe[1], errno, "could not set session leader.");

		// O_NOCTTY so the open does not steal the tty; TIOCSCTTY does.
		int slave = open(fTtyName, O_RDWR | O_NOCTTY);
		if (slave < 0) {
			char message[96];
			snprintf(message, sizeof(message), "can't open tty (%s).", fTtyName);
			FailSpawn(errorPipe[1], errno, message);
		}
		if (ioctl(slave, TIOCSCTTY, 0) != 0)
			FailSpawn(errorPipe[1], errno, "could not set controlling terminal.");

		signal(SIGCHLD, SIG_DFL);
		signal(SIGHUP, SIG_DFL);
		signal(SIGQUIT, SIG_DFL);
		signal(SIGTERM, SIG_DFL);
		signal(SIGINT, SIG_DFL);
		signal(SIGTTOU, SIG_DFL);

		sigset_t blockedSignals;
		sigemptyset(&blockedSignals);
		sigaddset(&blockedSignals, SIGUSR1);
		pthread_sigmask(SIG_UNBLOCK, &blockedSignals, NULL);

		struct termios tio;
		if (tcgetattr(slave, &tio) != 0)
			FailSpawn(errorPipe[1], errno, "failed to read terminal attributes.");
		initialize_termios(tio);

		dup2(slave, 0);
		dup2(slave, 1);
		dup2(slave, 2);
		if (slave > 2)
			close(slave);

		if (tcsetattr(0, TCSANOW, &tio) != 0)
			FailSpawn(errorPipe[1], errno, "failed to set terminal attributes.");

		if (ioctl(0, TIOCSWINSZ, &winSize) != 0)
			FailSpawn(errorPipe[1], errno, "failed to set window size.");
		if (tcsetpgrp(0, getpgrp()) != 0)
			FailSpawn(errorPipe[1], errno, "failed to set foreground process group.");

		setenv("COLORTERM", kColorTerminalType, 1);
		setenv("TERM", kTerminalType, 1);
		setenv("TTY", fTtyName, 1);
		setenv("TTYPE", fShellInfo.EncodingName(), 1);

		if (parameters.CurrentDirectory().Length() > 0
			&& chdir(parameters.CurrentDirectory().String()) != 0) {
			FailSpawn(errorPipe[1], errno, "failed to set working directory.");
		}

		execve(argv[0], (char* const*)argv, environ);

		char message[96];
		snprintf(message, sizeof(message), "cannot execute \"%s\": %s",
			argv[0], strerror(errno));
		FailSpawn(errorPipe[1], errno, message);
	}

	close(errorPipe[1]);
	SpawnError error;
	ssize_t got = 0;
	while (got < (ssize_t)sizeof(error)) {
		ssize_t n = read(errorPipe[0], (char*)&error + got, sizeof(error) - got);
		if (n == 0)
			break;
		if (n < 0) {
			if (errno == EINTR)
				continue;
			break;
		}
		got += n;
	}
	close(errorPipe[0]);

	if (got != 0) {
		if (got == (ssize_t)sizeof(error))
			fprintf(stderr, "%s\n", error.message);
		else
			fprintf(stderr, "Terminal: shell failed to start.\n");
		close(master);
		int status = 0;
		while (waitpid(fShellInfo.ProcessID(), &status, 0) < 0 && errno == EINTR)
			;
		fShellInfo.SetProcessID(-1);
		if (got == (ssize_t)sizeof(error) && error.code != 0)
			return B_FROM_POSIX_ERROR(error.code);
		return B_ERROR;
	}

	fFd = master;
	return B_OK;
}
