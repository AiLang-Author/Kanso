#include "InitControl.h"

#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include <poll.h>


static const char* kInitControlName = "kanso/init/control";
static const int kReplyTimeoutMs = 3000;


socklen_t
kanso_init_control_address(struct sockaddr_un* address)
{
	if (address == NULL)
		return 0;
	memset(address, 0, sizeof(*address));
	address->sun_family = AF_UNIX;
	size_t nameLen = strlen(kInitControlName);
	if (1 + nameLen > sizeof(address->sun_path))
		return 0;
	address->sun_path[0] = '\0';
	memcpy(address->sun_path + 1, kInitControlName, nameLen);
	return (socklen_t)(offsetof(struct sockaddr_un, sun_path) + 1 + nameLen);
}


static void
set_error(char* error, size_t errorLen, const char* text)
{
	if (error == NULL || errorLen == 0)
		return;
	if (text == NULL)
		text = "";
	snprintf(error, errorLen, "%s", text);
}


status_t
kanso_ask_init(bool reboot, char* error, size_t errorLen)
{
	set_error(error, errorLen, "");

	struct sockaddr_un address;
	socklen_t length = kanso_init_control_address(&address);
	if (length == 0)
		return B_BAD_VALUE;

	int fd = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
	if (fd < 0)
		return B_FROM_POSIX_ERROR(errno);

	if (connect(fd, (struct sockaddr*)&address, length) < 0) {
		int err = errno;
		close(fd);
		return B_FROM_POSIX_ERROR(err);
	}

	const char* line = reboot ? "REBOOT\n" : "POWEROFF\n";
	size_t lineLen = strlen(line);
	size_t sent = 0;
	while (sent < lineLen) {
		ssize_t n = send(fd, line + sent, lineLen - sent, MSG_NOSIGNAL);
		if (n < 0) {
			if (errno == EINTR)
				continue;
			int err = errno;
			close(fd);
			return B_FROM_POSIX_ERROR(err);
		}
		if (n == 0) {
			close(fd);
			return B_ERROR;
		}
		sent += (size_t)n;
	}

	char reply[256];
	size_t got = 0;
	while (got + 1 < sizeof(reply)) {
		struct pollfd pfd;
		pfd.fd = fd;
		pfd.events = POLLIN;
		pfd.revents = 0;
		int ready = poll(&pfd, 1, kReplyTimeoutMs);
		if (ready < 0) {
			if (errno == EINTR)
				continue;
			int err = errno;
			close(fd);
			return B_FROM_POSIX_ERROR(err);
		}
		if (ready == 0) {
			close(fd);
			return B_TIMED_OUT;
		}
		ssize_t n = recv(fd, reply + got, sizeof(reply) - 1 - got, 0);
		if (n < 0) {
			if (errno == EINTR)
				continue;
			int err = errno;
			close(fd);
			return B_FROM_POSIX_ERROR(err);
		}
		if (n == 0)
			break;
		got += (size_t)n;
		reply[got] = '\0';
		if (memchr(reply, '\n', got) != NULL)
			break;
	}
	close(fd);
	reply[got] = '\0';

	char* newline = strchr(reply, '\n');
	if (newline != NULL)
		*newline = '\0';

	if (strcmp(reply, "OK") == 0)
		return B_OK;

	if (strncmp(reply, "ERR", 3) == 0) {
		const char* text = reply + 3;
		if (*text == ' ')
			text++;
		set_error(error, errorLen, text);
		return B_ERROR;
	}

	return B_BAD_DATA;
}
