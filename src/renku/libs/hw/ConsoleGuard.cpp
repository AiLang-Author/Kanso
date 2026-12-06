#include "ConsoleGuard.h"

#include <cerrno>
#include <csignal>
#include <cstdlib>
#include <cstring>

#include <fcntl.h>
#include <linux/kd.h>
#include <sys/ioctl.h>
#include <termios.h>
#include <unistd.h>

namespace renku {
namespace {

volatile sig_atomic_t g_ttyFd = -1;
// VT keyboard mode before we set K_OFF; -1 when we didn't change it.
volatile sig_atomic_t g_oldKbMode = -1;

const int kFatalSignals[] = { SIGSEGV, SIGABRT, SIGBUS, SIGFPE, SIGILL };
const int kFatalCount = sizeof(kFatalSignals) / sizeof(kFatalSignals[0]);

struct sigaction g_oldInt;
struct sigaction g_oldTerm;
struct sigaction g_oldFatal[kFatalCount];
bool g_handlers = false;

// Async-signal-safe: ioctl and tcflush only.
void RestoreText() {
	int fd = (int)g_ttyFd;
	if (fd < 0)
		return;
	ioctl(fd, KDSETMODE, KD_TEXT);
	if (g_oldKbMode >= 0) {
		// Drop anything typed while the keyboard was off so the shell
		// doesn't run it.
		tcflush(fd, TCIFLUSH);
		ioctl(fd, KDSKBMODE, (int)g_oldKbMode);
		g_oldKbMode = -1;
	}
}

void OnTerm(int sig) {
	RestoreText();
	_exit(128 + sig);
}

void OnFatal(int sig) {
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
	sa.sa_handler = OnFatal;
	for (int i = 0; i < kFatalCount; i++)
		sigaction(kFatalSignals[i], &sa, &g_oldFatal[i]);
	atexit(OnExit);
	g_handlers = true;
}

void RemoveHandlers() {
	if (!g_handlers)
		return;
	sigaction(SIGINT, &g_oldInt, nullptr);
	sigaction(SIGTERM, &g_oldTerm, nullptr);
	for (int i = 0; i < kFatalCount; i++)
		sigaction(kFatalSignals[i], &g_oldFatal[i], nullptr);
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
	// Stop the VT from turning keystrokes into tty input; we read evdev.
	int kbMode;
	if (ioctl(fd, KDGKBMODE, &kbMode) == 0 && ioctl(fd, KDSKBMODE, K_OFF) == 0)
		g_oldKbMode = kbMode;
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
	if (fd_ >= 0 && g_ttyFd == fd_)
		RestoreText();
	else if (fd_ >= 0)
		ioctl(fd_, KDSETMODE, KD_TEXT);
	active_ = false;
}

}  // namespace renku
