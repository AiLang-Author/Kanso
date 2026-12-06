// __libc_argc / __libc_argv: Haiku's libroot exports these; glibc doesn't.
// glibc calls DT_INIT_ARRAY functions with (argc, argv, envp), for shared
// libraries as well as the executable, so we capture them at load time.
#include <SupportDefs.h>

extern "C" {

int __libc_argc = 0;
char** __libc_argv = nullptr;

}

namespace {

void
capture_args(int argc, char** argv, char** /*envp*/)
{
	__libc_argc = argc;
	__libc_argv = argv;
}

__attribute__((section(".init_array"), used))
void (*const kCaptureArgs)(int, char**, char**) = capture_args;

}  // namespace
