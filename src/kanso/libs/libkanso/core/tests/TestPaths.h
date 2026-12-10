// Test helpers and add-ons sit next to the test binary, in the build tree and
// in the installed guest (/usr/lib/kanso/tests), so resolve them from there.
#ifndef KANSO_CORE_TESTS_TEST_PATHS_H
#define KANSO_CORE_TESTS_TEST_PATHS_H

#include <climits>
#include <string>

#include <unistd.h>

inline std::string
TestPath(const char* name)
{
	char exe[PATH_MAX];
	ssize_t n = ::readlink("/proc/self/exe", exe, sizeof(exe) - 1);
	if (n <= 0)
		return name;
	exe[n] = '\0';
	std::string dir(exe);
	dir.resize(dir.rfind('/') + 1);
	return dir + name;
}

#endif  // KANSO_CORE_TESTS_TEST_PATHS_H
