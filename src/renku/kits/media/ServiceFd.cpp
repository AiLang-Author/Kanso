#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif

#include "ServiceFd.h"

#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

namespace renku {
namespace media {

namespace {

socklen_t
abstract_address(sockaddr_un* addr, const char* name)
{
	memset(addr, 0, sizeof(*addr));
	addr->sun_family = AF_UNIX;
	char path[96];
	int n = snprintf(path, sizeof(path), "renku/%u/service/%s",
		static_cast<unsigned>(geteuid()), name);
	if (n <= 0 || static_cast<size_t>(n) >= sizeof(addr->sun_path) - 1)
		return 0;
	memcpy(addr->sun_path + 1, path, static_cast<size_t>(n));
	return static_cast<socklen_t>(offsetof(sockaddr_un, sun_path) + 1
		+ static_cast<size_t>(n));
}

}  // namespace

int
service_listen(const char* name)
{
	int fd = socket(AF_UNIX, SOCK_SEQPACKET | SOCK_CLOEXEC, 0);
	if (fd < 0)
		return -1;
	sockaddr_un addr;
	socklen_t len = abstract_address(&addr, name);
	if (len == 0 || bind(fd, reinterpret_cast<sockaddr*>(&addr), len) != 0
		|| listen(fd, 16) != 0) {
		close(fd);
		return -1;
	}
	return fd;
}

int
service_connect(const char* name)
{
	int fd = socket(AF_UNIX, SOCK_SEQPACKET | SOCK_CLOEXEC, 0);
	if (fd < 0)
		return -1;
	sockaddr_un addr;
	socklen_t len = abstract_address(&addr, name);
	if (len == 0 || connect(fd, reinterpret_cast<sockaddr*>(&addr), len) != 0) {
		close(fd);
		return -1;
	}
	return fd;
}

int
service_send_fds(int fd, const void* header, size_t headerSize, const int* fds,
	size_t fdCount)
{
	if (fd < 0 || (header == nullptr && headerSize > 0) || fdCount > 8)
		return -1;
	iovec iov;
	iov.iov_base = const_cast<void*>(header);
	iov.iov_len = headerSize;
	char control[CMSG_SPACE(sizeof(int) * 8)];
	msghdr msg;
	memset(&msg, 0, sizeof(msg));
	msg.msg_iov = &iov;
	msg.msg_iovlen = 1;
	if (fdCount > 0 && fds != nullptr) {
		msg.msg_control = control;
		msg.msg_controllen = CMSG_SPACE(sizeof(int) * fdCount);
		cmsghdr* cmsg = CMSG_FIRSTHDR(&msg);
		cmsg->cmsg_level = SOL_SOCKET;
		cmsg->cmsg_type = SCM_RIGHTS;
		cmsg->cmsg_len = CMSG_LEN(sizeof(int) * fdCount);
		memcpy(CMSG_DATA(cmsg), fds, sizeof(int) * fdCount);
	}
	ssize_t n = sendmsg(fd, &msg, MSG_NOSIGNAL);
	return n < 0 ? -1 : 0;
}

int
service_recv_fds(int fd, void* header, size_t headerSize, int* fds,
	size_t fdCapacity)
{
	if (fd < 0 || fdCapacity > 8)
		return -1;
	iovec iov;
	iov.iov_base = header;
	iov.iov_len = headerSize;
	char control[CMSG_SPACE(sizeof(int) * 8)];
	msghdr msg;
	memset(&msg, 0, sizeof(msg));
	msg.msg_iov = &iov;
	msg.msg_iovlen = 1;
	msg.msg_control = control;
	msg.msg_controllen = sizeof(control);
	ssize_t n = recvmsg(fd, &msg, 0);
	if (n < 0)
		return -1;
	int got = 0;
	for (cmsghdr* cmsg = CMSG_FIRSTHDR(&msg); cmsg != nullptr;
		cmsg = CMSG_NXTHDR(&msg, cmsg)) {
		if (cmsg->cmsg_level != SOL_SOCKET || cmsg->cmsg_type != SCM_RIGHTS)
			continue;
		size_t bytes = cmsg->cmsg_len - CMSG_LEN(0);
		size_t count = bytes / sizeof(int);
		const int* incoming = reinterpret_cast<const int*>(CMSG_DATA(cmsg));
		for (size_t i = 0; i < count; i++) {
			if (fds != nullptr && static_cast<size_t>(got) < fdCapacity)
				fds[got] = incoming[i];
			else
				close(incoming[i]);
			got++;
		}
	}
	return got;
}

}  // namespace media
}  // namespace renku
