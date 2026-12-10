/*
 * Copyright 2013, Ingo Weinhold, ingo_weinhold@gmx.de.
 * Distributed under the terms of the MIT License.
 */


#include <OS.h>

#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

// Kanso is x86-64 only. Kanso's primary packaging arch is a build-system
// define; there is no runtime loader and no secondary architecture.
#ifndef __KANSO_PRIMARY_PACKAGING_ARCH
#	define __KANSO_PRIMARY_PACKAGING_ARCH "x86_64"
#endif
#ifndef kSystemLibDirectory
#	define kSystemLibDirectory "/boot/system/lib"
#endif

static const char* const kArchitecture = B_KANSO_ABI_NAME;
static const char* const kPrimaryArchitecture = __KANSO_PRIMARY_PACKAGING_ARCH;

#ifdef __KANSO_ARCH_X86
	static const char* const kSiblingArchitectures[] = {"x86_gcc2", "x86"};
	static const size_t kSiblingArchitectureCount
		= sizeof(kSiblingArchitectures) / sizeof(const char*);
#else
	static const char* const* kSiblingArchitectures = nullptr;
	static const size_t kSiblingArchitectureCount = 0;
#endif


static bool
has_secondary_architecture(const char* architecture)
{
	if (strcmp(architecture, kPrimaryArchitecture) == 0)
		return false;

	char path[B_PATH_NAME_LENGTH];
	snprintf(path, sizeof(path), kSystemLibDirectory "/%s/libroot.so",
		architecture);

	struct stat st;
	return lstat(path, &st) == 0;
}


// #pragma mark -


extern "C" {


const char*
__get_architecture()
{
	return kArchitecture;
}


const char*
__get_primary_architecture()
{
	return kPrimaryArchitecture;
}


size_t
__get_secondary_architectures(const char** architectures, size_t count)
{
	size_t index = 0;

	// If this is an architecture that could be a primary or secondary
	// architecture, check for which architectures a libroot.so is present.
	if (kSiblingArchitectureCount > 0) {
		for (size_t i = 0; i < kSiblingArchitectureCount; i++) {
			const char* architecture = kSiblingArchitectures[i];
			if (!has_secondary_architecture(architecture))
				continue;

			if (index < count)
				architectures[index] = architecture;
			index++;
		}
	}

	return index;
}


size_t
__get_architectures(const char** architectures, size_t count)
{
	if (count == 0)
		return __get_secondary_architectures(NULL, 0) + 1;

	architectures[0] = __get_primary_architecture();
	return __get_secondary_architectures(architectures + 1, count -1) + 1;
}


const char*
__guess_architecture_for_path(const char* path)
{
	// x86-64 has no sibling packaging architectures, so the upstream runtime
	// loader / path guess (which would pull in L4's find_paths) never runs.
	if (kSiblingArchitectureCount == 0) {
		(void)path;
		return kPrimaryArchitecture;
	}

	(void)path;
	return kPrimaryArchitecture;
}


B_DEFINE_WEAK_ALIAS(__get_architecture, get_architecture);
B_DEFINE_WEAK_ALIAS(__get_primary_architecture, get_primary_architecture);
B_DEFINE_WEAK_ALIAS(__get_secondary_architectures, get_secondary_architectures);
B_DEFINE_WEAK_ALIAS(__get_architectures, get_architectures);
B_DEFINE_WEAK_ALIAS(__guess_architecture_for_path, guess_architecture_for_path);

}
