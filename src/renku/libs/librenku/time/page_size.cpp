#include <OS.h>

#include <cstdio>
#include <cstdlib>

#include <unistd.h>

namespace {

// B_PAGE_SIZE is a fixed Haiku constant. Abort if this host's page size
// disagrees, rather than letting mmap math silently use the wrong size.
void
CheckPageSize(int /*argc*/, char** /*argv*/, char** /*envp*/)
{
	const long page = ::sysconf(_SC_PAGESIZE);
	if (page == B_PAGE_SIZE)
		return;
	std::fprintf(stderr,
		"librenku: B_PAGE_SIZE is %d but sysconf(_SC_PAGESIZE) is %ld\n",
		B_PAGE_SIZE, page);
	std::abort();
}

__attribute__((section(".init_array"), used))
void (*const kCheckPageSize)(int, char**, char**) = CheckPageSize;

}  // namespace
