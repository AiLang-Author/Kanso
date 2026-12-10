#include <dlfcn.h>
#include <stdio.h>

/* The kits still have undefined symbols owned by other lanes. A normal
   executable will not load. The tests live in a shared library opened
   with RTLD_LAZY so only the symbols the tests call are resolved. */

int
main(int argc, char** argv)
{
	void* library = dlopen(KANSO_TEST_LIB, RTLD_LAZY | RTLD_GLOBAL);
	if (library == NULL) {
		fprintf(stderr, "dlopen %s: %s\n", KANSO_TEST_LIB, dlerror());
		return 1;
	}
	using run_fn = int (*)(int, char**);
	run_fn run = reinterpret_cast<run_fn>(dlsym(library, "kanso_run_tests"));
	if (run == NULL) {
		fprintf(stderr, "dlsym kanso_run_tests: %s\n", dlerror());
		return 1;
	}
	return run(argc, argv);
}
