#include "ClientTeamWatcher.h"

#include <errno.h>
#include <fcntl.h>
#include <sys/epoll.h>
#include <sys/syscall.h>
#include <unistd.h>

#include <map>
#include <mutex>
#include <thread>

#ifndef SYS_pidfd_open
#define SYS_pidfd_open 434
#endif


namespace {

std::mutex sLock;
std::map<int, port_id> sPortByPidfd;
int sEpoll = -1;


void
WatchLoop(int epollFd)
{
	for (;;) {
		epoll_event events[16];
		int count = epoll_wait(epollFd, events, 16, -1);
		if (count < 0) {
			if (errno == EINTR)
				continue;
			return;
		}
		for (int i = 0; i < count; i++) {
			int pidfd = events[i].data.fd;
			port_id port = -1;
			{
				std::lock_guard<std::mutex> lock(sLock);
				auto it = sPortByPidfd.find(pidfd);
				if (it == sPortByPidfd.end())
					continue;
				port = it->second;
				sPortByPidfd.erase(it);
				epoll_ctl(epollFd, EPOLL_CTL_DEL, pidfd, nullptr);
				close(pidfd);
			}
			// The client is gone: the ServerApp's read fails and it asks
			// the Desktop to delete it (AS_DELETE_APP).
			delete_port(port);
		}
	}
}

}  // namespace


namespace ClientTeamWatcher {

status_t
Watch(team_id team, port_id port)
{
	if (team <= 0 || port < 0)
		return B_BAD_VALUE;

	int pidfd = static_cast<int>(syscall(SYS_pidfd_open, team, 0));
	if (pidfd < 0)
		return errno == ESRCH ? B_BAD_TEAM_ID : B_FROM_POSIX_ERROR(errno);
	fcntl(pidfd, F_SETFD, FD_CLOEXEC);

	std::lock_guard<std::mutex> lock(sLock);
	if (sEpoll < 0) {
		sEpoll = epoll_create1(EPOLL_CLOEXEC);
		if (sEpoll < 0) {
			status_t error = B_FROM_POSIX_ERROR(errno);
			close(pidfd);
			return error;
		}
		std::thread(WatchLoop, sEpoll).detach();
	}

	epoll_event event = {};
	event.events = EPOLLIN;
	event.data.fd = pidfd;
	if (epoll_ctl(sEpoll, EPOLL_CTL_ADD, pidfd, &event) != 0) {
		status_t error = B_FROM_POSIX_ERROR(errno);
		close(pidfd);
		return error;
	}
	sPortByPidfd[pidfd] = port;
	return B_OK;
}


void
Forget(port_id port)
{
	std::lock_guard<std::mutex> lock(sLock);
	for (auto it = sPortByPidfd.begin(); it != sPortByPidfd.end(); ++it) {
		if (it->second != port)
			continue;
		epoll_ctl(sEpoll, EPOLL_CTL_DEL, it->first, nullptr);
		close(it->first);
		sPortByPidfd.erase(it);
		return;
	}
}

}  // namespace ClientTeamWatcher
