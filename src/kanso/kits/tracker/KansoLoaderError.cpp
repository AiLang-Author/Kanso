#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif

#include <cerrno>
#include <cctype>
#include <cstring>
#include <string>
#include <vector>

#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <spawn.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#include "KansoLoaderError.h"

extern "C" char** environ;

namespace {

constexpr size_t kMaxTraceBytes = 64 * 1024;
constexpr int kTraceTimeoutMs = 5000;

struct TraceClock {
	timespec deadline;

	explicit TraceClock(int milliseconds)
	{
		clock_gettime(CLOCK_MONOTONIC, &deadline);
		deadline.tv_sec += milliseconds / 1000;
		deadline.tv_nsec += static_cast<long>(milliseconds % 1000) * 1000000L;
		if (deadline.tv_nsec >= 1000000000L) {
			deadline.tv_sec += 1;
			deadline.tv_nsec -= 1000000000L;
		}
	}

	int RemainingMs() const
	{
		timespec now;
		if (clock_gettime(CLOCK_MONOTONIC, &now) != 0)
			return 0;
		long sec = deadline.tv_sec - now.tv_sec;
		long nsec = deadline.tv_nsec - now.tv_nsec;
		if (nsec < 0) {
			--sec;
			nsec += 1000000000L;
		}
		if (sec < 0)
			return 0;
		const long long ms = static_cast<long long>(sec) * 1000
			+ nsec / 1000000L;
		if (ms <= 0)
			return (sec > 0 || nsec > 0) ? 1 : 0;
		if (ms > 600000)
			return 600000;
		return static_cast<int>(ms);
	}
};

std::string
Trim(const std::string& text)
{
	size_t begin = 0;
	while (begin < text.size()
		&& (text[begin] == ' ' || text[begin] == '\t' || text[begin] == '\r'))
		++begin;
	size_t end = text.size();
	while (end > begin
		&& (text[end - 1] == ' ' || text[end - 1] == '\t'
			|| text[end - 1] == '\r'))
		--end;
	return text.substr(begin, end - begin);
}

void
CollectLine(const std::string& raw, std::vector<std::string>* items)
{
	const std::string line = Trim(raw);
	if (line.empty())
		return;

	const std::string notFound = "=> not found";
	const size_t at = line.find(notFound);
	if (at != std::string::npos) {
		const std::string name = Trim(line.substr(0, at));
		if (!name.empty())
			items->push_back(name);
		return;
	}

	std::string lower = line;
	for (char& c : lower)
		c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
	const bool errorLine = lower.find("error") != std::string::npos
		|| lower.find("undefined symbol") != std::string::npos;
	if (!errorLine)
		return;

	const std::string symKey = "undefined symbol:";
	const size_t sym = lower.find(symKey);
	if (sym != std::string::npos) {
		const std::string name = Trim(line.substr(sym + symKey.size()));
		if (!name.empty()) {
			items->push_back(name);
			return;
		}
	}

	const std::string libKey = "shared libraries:";
	const size_t lib = lower.find(libKey);
	if (lib != std::string::npos) {
		std::string rest = Trim(line.substr(lib + libKey.size()));
		const size_t colon = rest.find(':');
		if (colon != std::string::npos)
			rest = Trim(rest.substr(0, colon));
		if (!rest.empty()) {
			items->push_back(rest);
			return;
		}
	}
	items->push_back(line);
}

std::string
JoinDetails(const std::vector<std::string>& items)
{
	std::string out;
	for (size_t i = 0; i < items.size(); ++i) {
		if (i > 0)
			out += ", ";
		out += items[i];
	}
	return out;
}

void
ParseTrace(const std::string& output, std::vector<std::string>* items)
{
	size_t pos = 0;
	while (pos < output.size()) {
		size_t end = output.find('\n', pos);
		if (end == std::string::npos)
			end = output.size();
		CollectLine(output.substr(pos, end - pos), items);
		if (end >= output.size())
			break;
		pos = end + 1;
	}
}

void
CopyEnvWithTrace(std::vector<std::string>* storage, std::vector<char*>* envp)
{
	bool replaced = false;
	if (environ != nullptr) {
		for (char** it = environ; *it != nullptr; ++it) {
			std::string item(*it);
			if (item.compare(0, 24, "LD_TRACE_LOADED_OBJECTS=") == 0) {
				item = "LD_TRACE_LOADED_OBJECTS=1";
				replaced = true;
			}
			storage->push_back(std::move(item));
		}
	}
	if (!replaced)
		storage->push_back("LD_TRACE_LOADED_OBJECTS=1");
	envp->reserve(storage->size() + 1);
	for (std::string& item : *storage)
		envp->push_back(item.data());
	envp->push_back(nullptr);
}

void
ReapChild(pid_t pid, TraceClock* clock, bool killNow)
{
	if (killNow)
		::kill(pid, SIGKILL);
	for (;;) {
		int status = 0;
		const pid_t got = ::waitpid(pid, &status, WNOHANG);
		if (got == pid)
			return;
		if (got < 0 && errno != EINTR)
			return;
		if (clock->RemainingMs() <= 0) {
			::kill(pid, SIGKILL);
			for (;;) {
				const pid_t waited = ::waitpid(pid, &status, 0);
				if (waited == pid || (waited < 0 && errno != EINTR))
					return;
			}
		}
		::poll(nullptr, 0, 10);
	}
}

status_t
ReadTrace(int fd, TraceClock* clock, std::string* output, bool* sawEof)
{
	*sawEof = false;
	const int flags = ::fcntl(fd, F_GETFL);
	if (flags < 0 || ::fcntl(fd, F_SETFL, flags | O_NONBLOCK) < 0)
		return B_FROM_POSIX_ERROR(errno);

	std::string data;
	status_t error = B_OK;
	bool timedOut = false;
	while (data.size() < kMaxTraceBytes) {
		if (clock->RemainingMs() <= 0) {
			timedOut = true;
			break;
		}
		char buf[4096];
		const size_t space = kMaxTraceBytes - data.size();
		const size_t chunk = space < sizeof(buf) ? space : sizeof(buf);
		const ssize_t n = ::read(fd, buf, chunk);
		if (n > 0) {
			data.append(buf, static_cast<size_t>(n));
			continue;
		}
		if (n == 0) {
			*sawEof = true;
			break;
		}
		if (errno == EINTR)
			continue;
		if (errno == EAGAIN || errno == EWOULDBLOCK) {
			pollfd pfd;
			std::memset(&pfd, 0, sizeof(pfd));
			pfd.fd = fd;
			pfd.events = POLLIN;
			const int pr = ::poll(&pfd, 1, clock->RemainingMs());
			if (pr == 0) {
				timedOut = true;
				break;
			}
			if (pr < 0 && errno == EINTR)
				continue;
			if (pr < 0) {
				error = B_FROM_POSIX_ERROR(errno);
				break;
			}
			continue;
		}
		error = B_FROM_POSIX_ERROR(errno);
		break;
	}
	*output = std::move(data);
	if (timedOut && error == B_OK)
		return B_TIMED_OUT;
	return error;
}

}  // namespace

status_t
KansoLoaderErrorDetails(const char* path, std::string& details)
{
	if (path == nullptr || path[0] == '\0')
		return B_BAD_VALUE;

	int pipes[2] = {-1, -1};
	if (::pipe2(pipes, O_CLOEXEC) != 0)
		return B_FROM_POSIX_ERROR(errno);

	posix_spawn_file_actions_t actions;
	const int initRc = ::posix_spawn_file_actions_init(&actions);
	if (initRc != 0) {
		::close(pipes[0]);
		::close(pipes[1]);
		return B_FROM_POSIX_ERROR(initRc);
	}

	int actionRc = ::posix_spawn_file_actions_adddup2(&actions, pipes[1],
		STDOUT_FILENO);
	if (actionRc == 0) {
		actionRc = ::posix_spawn_file_actions_adddup2(&actions, pipes[1],
			STDERR_FILENO);
	}
	if (actionRc == 0)
		actionRc = ::posix_spawn_file_actions_addclose(&actions, pipes[0]);
	if (actionRc == 0)
		actionRc = ::posix_spawn_file_actions_addclose(&actions, pipes[1]);
	if (actionRc != 0) {
		::posix_spawn_file_actions_destroy(&actions);
		::close(pipes[0]);
		::close(pipes[1]);
		return B_FROM_POSIX_ERROR(actionRc);
	}

	std::vector<std::string> envStorage;
	std::vector<char*> envp;
	CopyEnvWithTrace(&envStorage, &envp);

	char* argv[] = {const_cast<char*>(path), nullptr};
	pid_t pid = -1;
	const int spawnRc = ::posix_spawn(&pid, path, &actions, nullptr, argv,
		envp.data());
	::posix_spawn_file_actions_destroy(&actions);
	::close(pipes[1]);

	if (spawnRc != 0) {
		::close(pipes[0]);
		return B_FROM_POSIX_ERROR(spawnRc);
	}

	TraceClock clock(kTraceTimeoutMs);
	std::string output;
	bool sawEof = false;
	const status_t readStatus = ReadTrace(pipes[0], &clock, &output, &sawEof);
	::close(pipes[0]);

	const bool capped = output.size() >= kMaxTraceBytes;
	ReapChild(pid, &clock, !sawEof || capped);

	std::vector<std::string> items;
	ParseTrace(output, &items);
	if (!items.empty()) {
		details = JoinDetails(items);
		return B_OK;
	}
	if (readStatus != B_OK)
		return readStatus;
	// The loader ran and named nothing missing. The caller wanted a reason.
	return B_ERROR;
}
