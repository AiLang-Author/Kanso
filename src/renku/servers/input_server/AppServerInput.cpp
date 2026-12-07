#include "AppServerInput.h"

#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include <sys/socket.h>


AppServerInput::AppServerInput(void (*onScreen)(int width, int height,
		void* user), void* user)
	:
	fOnScreen(onScreen),
	fUser(user),
	fFd(-1)
{
}


AppServerInput::~AppServerInput()
{
	Close();
}


status_t
AppServerInput::Connect()
{
	if (fFd >= 0)
		return B_OK;

	struct sockaddr_un address;
	socklen_t length = renku_input_socket_address(&address, getuid());
	if (length == 0)
		return B_BAD_VALUE;

	int fd = socket(AF_UNIX, SOCK_SEQPACKET | SOCK_CLOEXEC, 0);
	if (fd < 0)
		return B_FROM_POSIX_ERROR(errno);
	if (connect(fd, (struct sockaddr*)&address, length) < 0) {
		int err = errno;
		close(fd);
		return B_FROM_POSIX_ERROR(err);
	}
	fFd = fd;
	return B_OK;
}


void
AppServerInput::Close()
{
	if (fFd >= 0) {
		close(fFd);
		fFd = -1;
	}
}


status_t
AppServerInput::DrainScreen()
{
	if (fFd < 0)
		return B_NO_INIT;

	for (;;) {
		renku_input_screen screen;
		ssize_t n = recv(fFd, &screen, sizeof(screen), MSG_DONTWAIT);
		if (n < 0) {
			if (errno == EAGAIN || errno == EWOULDBLOCK)
				return B_OK;
			int err = errno;
			Close();
			return B_FROM_POSIX_ERROR(err);
		}
		if (n == 0) {
			Close();
			return B_ERROR;
		}
		if (n == (ssize_t)sizeof(screen)
			&& screen.magic == RENKU_INPUT_SCREEN_MAGIC
			&& screen.version == RENKU_INPUT_VERSION
			&& screen.type == RENKU_INPUT_SCREEN_BOUNDS
			&& fOnScreen != NULL) {
			fOnScreen(screen.width, screen.height, fUser);
		}
	}
}


status_t
AppServerInput::Send(const renku_input_event* events, int count)
{
	if (count < 0)
		return B_BAD_VALUE;
	if (count == 0)
		return B_OK;

	status_t status = Connect();
	if (status != B_OK)
		return status;
	status = DrainScreen();
	if (status != B_OK)
		return status;

#pragma pack(push, 1)
	struct packet {
		renku_input_batch_header header;
		renku_input_event events[RENKU_INPUT_MAX_BATCH];
	};
#pragma pack(pop)

	int offset = 0;
	while (offset < count) {
		int batch = count - offset;
		if (batch > RENKU_INPUT_MAX_BATCH)
			batch = RENKU_INPUT_MAX_BATCH;

		packet body;
		memset(&body, 0, sizeof(body.header));
		body.header.magic = RENKU_INPUT_BATCH_MAGIC;
		body.header.version = RENKU_INPUT_VERSION;
		body.header.count = (uint16_t)batch;
		memcpy(body.events, events + offset,
			(size_t)batch * sizeof(renku_input_event));

		size_t bytes = sizeof(body.header)
			+ (size_t)batch * sizeof(renku_input_event);
		ssize_t wrote = send(fFd, &body, bytes, MSG_NOSIGNAL);
		if (wrote != (ssize_t)bytes) {
			int err = errno;
			Close();
			if (wrote < 0)
				return B_FROM_POSIX_ERROR(err);
			return B_ERROR;
		}
		offset += batch;
	}
	return B_OK;
}
