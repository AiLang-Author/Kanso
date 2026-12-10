#include <OS.h>

#include <cstdarg>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include <pthread.h>
#include <sys/prctl.h>

namespace {

// Mirrors B_TEAM_DEBUG_DEBUGGER_DISABLED: non-zero means debugger() is off.
volatile sig_atomic_t gDebuggerDisabled = 0;

}  // namespace

namespace {

// Serializes debug_printf with itself. stderr's own lock covers other stdio,
// but only this mutex keeps one call's bytes together against another call.
pthread_mutex_t gDebugPrintfLock = PTHREAD_MUTEX_INITIALIZER;

}  // namespace

// One formatted chunk under the mutex. Flushed when it contains a newline so
// redirected stderr (fully buffered) still behaves as line-buffered for traces.
extern "C" int
debug_printf(const char* format, ...)
{
	if (format == nullptr)
		return -1;

	std::va_list args;
	va_start(args, format);
	std::va_list copy;
	va_copy(copy, args);
	const int needed = std::vsnprintf(nullptr, 0, format, args);
	va_end(args);
	if (needed < 0) {
		va_end(copy);
		return needed;
	}

	const size_t bytes = static_cast<size_t>(needed);
	char stack[1024];
	char* heap = nullptr;
	char* buf = stack;
	if (bytes >= sizeof(stack)) {
		heap = static_cast<char*>(std::malloc(bytes + 1));
		if (heap == nullptr) {
			va_end(copy);
			return -1;
		}
		buf = heap;
	}
	std::vsnprintf(buf, bytes + 1, format, copy);
	va_end(copy);

	pthread_mutex_lock(&gDebugPrintfLock);
	const size_t wrote = std::fwrite(buf, 1, bytes, stderr);
	if (std::memchr(buf, '\n', bytes) != nullptr)
		std::fflush(stderr);
	pthread_mutex_unlock(&gDebugPrintfLock);

	std::free(heap);
	return wrote == bytes ? needed : -1;
}

extern "C" void
debugger(const char* message)
{
	std::fprintf(stderr, "debugger(): %s\n",
		message != nullptr ? message : "");
	if (gDebuggerDisabled)
		return;
	std::raise(SIGTRAP);
}

// state != 0 disables, 0 re-enables. Returns 1 if the debugger was enabled
// before this call, else 0 (upstream _user_disable_debugger). Also flips
// PR_SET_DUMPABLE so a disabled process is not dumpable. Restoring
// dumpable can fail after a setuid transition; the flag still updates.
extern "C" int
disable_debugger(int state)
{
	const int wasEnabled = gDebuggerDisabled ? 0 : 1;
	if (state) {
		gDebuggerDisabled = 1;
		(void)::prctl(PR_SET_DUMPABLE, 0, 0, 0, 0);
	} else {
		gDebuggerDisabled = 0;
		(void)::prctl(PR_SET_DUMPABLE, 1, 0, 0, 0);
	}
	return wasEnabled;
}
