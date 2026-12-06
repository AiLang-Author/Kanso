#include "ConsoleGuard.h"

#include <cerrno>
#include <csignal>
#include <cstdlib>
#include <cstring>

#include <fcntl.h>
#include <linux/kd.h>
#include <sys/ioctl.h>
#include <unistd.h>

namespace renku {
namespace {

volatile sig_atomic_t g_ttyFd = -1;

struct sigaction g_oldInt;
struct sigaction g_oldTerm;
struct sigaction g_oldSegv;
bool g_handlers = false;

void RestoreText() {
	int fd = (int)g_ttyFd;
	if (fd >= 0)
		ioctl(fd, KDSETMODE, KD_TEXT);
}

void OnTerm(int sig) {
	RestoreText();
	_exit(128 + sig);
}

void OnSegv(int sig) {
	RestoreText();
	raise(sig);
}

void OnExit() {
	RestoreText();
	g_ttyFd = -1;
}

void InstallHandlers() {
	if (g_handlers)
		return;
	struct sigaction sa;
	memset(&sa, 0, sizeof(sa));
	sigemptyset(&sa.sa_mask);
	sa.sa_handler = OnTerm;
	sigaction(SIGINT, &sa, &g_oldInt);
	sigaction(SIGTERM, &sa, &g_oldTerm);
	sa.sa_flags = SA_RESETHAND;
	sa.sa_handler = OnSegv;
	sigaction(SIGSEGV, &sa, &g_oldSegv);
	atexit(OnExit);
	g_handlers = true;
}

void RemoveHandlers() {
	if (!g_handlers)
		return;
	sigaction(SIGINT, &g_oldInt, nullptr);
	sigaction(SIGTERM, &g_oldTerm, nullptr);
	sigaction(SIGSEGV, &g_oldSegv, nullptr);
	g_handlers = false;
}

}  // namespace

ConsoleGuard::ConsoleGuard()
	: fd_(-1),
	  own_(false),
	  active_(false) {
}

ConsoleGuard::~ConsoleGuard() {
	Restore();
	RemoveHandlers();
	if (g_ttyFd == fd_)
		g_ttyFd = -1;
	if (own_ && fd_ >= 0)
		::close(fd_);
	fd_ = -1;
	own_ = false;
}

int ConsoleGuard::Activate(const char* path) {
	if (path == nullptr || path[0] == '\0')
		path = "/dev/tty0";
	int fd = ::open(path, O_RDWR | O_NOCTTY | O_CLOEXEC);
	if (fd < 0)
		return -errno;
	int rc = FinishActivate(fd, true);
	if (rc != 0)
		::close(fd);
	return rc;
}

int ConsoleGuard::ActivateFd(int fd) {
	if (fd < 0)
		return -EBADF;
	return FinishActivate(fd, false);
}

int ConsoleGuard::FinishActivate(int fd, bool own) {
	if (active_)
		return -EBUSY;
	if (ioctl(fd, KDSETMODE, KD_GRAPHICS) < 0)
		return -errno;
	fd_ = fd;
	own_ = own;
	active_ = true;
	g_ttyFd = fd;
	InstallHandlers();
	return 0;
}

void ConsoleGuard::Restore() {
	if (!active_)
		return;
	if (fd_ >= 0)
		ioctl(fd_, KDSETMODE, KD_TEXT);
	active_ = false;
}

}  // namespace renku
