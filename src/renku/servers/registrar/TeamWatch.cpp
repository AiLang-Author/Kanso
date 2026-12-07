#include "TeamWatch.h"

#include <errno.h>
#include <pthread.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>

#include <sys/epoll.h>
#include <sys/eventfd.h>
#include <sys/syscall.h>

#include <unordered_map>

struct TeamWatch::State {
	State()
		:
		callback(NULL),
		user(NULL),
		epfd(-1),
		wake(-1),
		started(false),
		stop(false)
	{
		pthread_mutex_init(&mutex, NULL);
	}

	~State()
	{
		pthread_mutex_destroy(&mutex);
	}

	void (*callback)(team_id team, void* user);
	void* user;
	int epfd;
	int wake;
	bool started;
	bool stop;
	pthread_t thread;
	pthread_mutex_t mutex;
	std::unordered_map<int, team_id> teamByFd;
	std::unordered_map<team_id, int> fdByTeam;
};


static int
open_pidfd(pid_t pid)
{
	return static_cast<int>(syscall(SYS_pidfd_open, pid, 0));
}


void*
TeamWatch::_Thread(void* arg)
{
	TeamWatch::State* state = static_cast<TeamWatch::State*>(arg);
	for (;;) {
		struct epoll_event event;
		int ready = epoll_wait(state->epfd, &event, 1, -1);
		if (ready < 0) {
			if (errno == EINTR)
				continue;
			break;
		}
		if (ready == 0)
			continue;

		int fd = event.data.fd;
		if (fd == state->wake) {
			uint64_t value = 0;
			ssize_t n = read(fd, &value, sizeof(value));
			(void)n;
			pthread_mutex_lock(&state->mutex);
			bool stop = state->stop;
			pthread_mutex_unlock(&state->mutex);
			if (stop)
				break;
			continue;
		}

		team_id team = -1;
		bool known = false;
		pthread_mutex_lock(&state->mutex);
		std::unordered_map<int, team_id>::iterator it = state->teamByFd.find(fd);
		if (it != state->teamByFd.end()) {
			team = it->second;
			known = true;
			state->fdByTeam.erase(team);
			state->teamByFd.erase(it);
			epoll_ctl(state->epfd, EPOLL_CTL_DEL, fd, NULL);
			close(fd);
		}
		void (*callback)(team_id, void*) = state->callback;
		void* user = state->user;
		pthread_mutex_unlock(&state->mutex);

		if (known && callback != NULL)
			callback(team, user);
	}
	return NULL;
}


TeamWatch::TeamWatch()
	:
	fState(new State)
{
}


TeamWatch::~TeamWatch()
{
	Stop();
	delete fState;
}


status_t
TeamWatch::Start(void (*callback)(team_id team, void* user), void* user)
{
	if (fState->started)
		return B_OK;

	fState->callback = callback;
	fState->user = user;
	fState->stop = false;

	fState->epfd = epoll_create1(EPOLL_CLOEXEC);
	if (fState->epfd < 0)
		return B_FROM_POSIX_ERROR(errno);

	fState->wake = eventfd(0, EFD_CLOEXEC | EFD_NONBLOCK);
	if (fState->wake < 0) {
		int error = errno;
		close(fState->epfd);
		fState->epfd = -1;
		return B_FROM_POSIX_ERROR(error);
	}

	struct epoll_event event;
	memset(&event, 0, sizeof(event));
	event.events = EPOLLIN;
	event.data.fd = fState->wake;
	if (epoll_ctl(fState->epfd, EPOLL_CTL_ADD, fState->wake, &event) < 0) {
		int error = errno;
		close(fState->wake);
		close(fState->epfd);
		fState->wake = -1;
		fState->epfd = -1;
		return B_FROM_POSIX_ERROR(error);
	}

	int created = pthread_create(&fState->thread, NULL, &TeamWatch::_Thread, fState);
	if (created != 0) {
		close(fState->wake);
		close(fState->epfd);
		fState->wake = -1;
		fState->epfd = -1;
		return B_FROM_POSIX_ERROR(created);
	}
	fState->started = true;
	return B_OK;
}


status_t
TeamWatch::Watch(team_id team)
{
	if (!fState->started)
		return B_NO_INIT;
	if (team <= 0)
		return B_BAD_VALUE;

	pthread_mutex_lock(&fState->mutex);
	if (fState->fdByTeam.find(team) != fState->fdByTeam.end()) {
		pthread_mutex_unlock(&fState->mutex);
		return B_OK;
	}
	pthread_mutex_unlock(&fState->mutex);

	int fd = open_pidfd(team);
	if (fd < 0)
		return B_FROM_POSIX_ERROR(errno);

	struct epoll_event event;
	memset(&event, 0, sizeof(event));
	event.events = EPOLLIN;
	event.data.fd = fd;

	pthread_mutex_lock(&fState->mutex);
	if (fState->fdByTeam.find(team) != fState->fdByTeam.end()) {
		pthread_mutex_unlock(&fState->mutex);
		close(fd);
		return B_OK;
	}
	if (epoll_ctl(fState->epfd, EPOLL_CTL_ADD, fd, &event) < 0) {
		int error = errno;
		pthread_mutex_unlock(&fState->mutex);
		close(fd);
		return B_FROM_POSIX_ERROR(error);
	}
	fState->fdByTeam[team] = fd;
	fState->teamByFd[fd] = team;
	pthread_mutex_unlock(&fState->mutex);
	return B_OK;
}


status_t
TeamWatch::Unwatch(team_id team)
{
	if (!fState->started)
		return B_OK;

	pthread_mutex_lock(&fState->mutex);
	std::unordered_map<team_id, int>::iterator it = fState->fdByTeam.find(team);
	if (it == fState->fdByTeam.end()) {
		pthread_mutex_unlock(&fState->mutex);
		return B_OK;
	}
	int fd = it->second;
	fState->fdByTeam.erase(it);
	fState->teamByFd.erase(fd);
	epoll_ctl(fState->epfd, EPOLL_CTL_DEL, fd, NULL);
	close(fd);
	pthread_mutex_unlock(&fState->mutex);
	return B_OK;
}


void
TeamWatch::Stop()
{
	if (fState == NULL || !fState->started)
		return;

	pthread_mutex_lock(&fState->mutex);
	fState->stop = true;
	pthread_mutex_unlock(&fState->mutex);

	uint64_t one = 1;
	ssize_t n = write(fState->wake, &one, sizeof(one));
	(void)n;
	pthread_join(fState->thread, NULL);

	pthread_mutex_lock(&fState->mutex);
	for (std::unordered_map<int, team_id>::iterator it = fState->teamByFd.begin();
			it != fState->teamByFd.end(); ++it)
		close(it->first);
	fState->teamByFd.clear();
	fState->fdByTeam.clear();
	pthread_mutex_unlock(&fState->mutex);

	close(fState->wake);
	close(fState->epfd);
	fState->wake = -1;
	fState->epfd = -1;
	fState->started = false;
}
