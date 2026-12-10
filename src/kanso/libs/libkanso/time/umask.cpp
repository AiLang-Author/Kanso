#include <umask.h>

#include <sys/stat.h>

// Fallback until the init_array runs. Later umask() calls are not copied
// here; Kanso's __gUmask is a snapshot taken when libroot loads.
mode_t __gUmask = 022;

namespace {

void
CaptureUmask(int /*argc*/, char** /*argv*/, char** /*envp*/)
{
	const mode_t previous = ::umask(0);
	::umask(previous);
	__gUmask = previous;
}

__attribute__((section(".init_array"), used))
void (*const kCaptureUmask)(int, char**, char**) = CaptureUmask;

}  // namespace
