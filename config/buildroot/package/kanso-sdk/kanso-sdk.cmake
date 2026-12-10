# Kanso SDK toolchain file.
#
# Native build. This file does not set CMAKE_SYSTEM_NAME, so CMake does
# not treat the project as a cross compile.
#
# Baseline is x86-64 (SSE2). The Phenom II has no SSSE3, SSE4.1, SSE4.2,
# or AVX. gcc is also configured --with-arch=x86-64; these flags keep a
# project that clears CMAKE_C_FLAGS from drifting upward.
#
# Parallelism: one compile job per 1.5 GiB of MemTotal, at least 1, never
# more than nproc. On the 8 GB / 6-core Phenom that is 5. The cmake and
# make wrappers export CMAKE_BUILD_PARALLEL_LEVEL for a later
# `cmake --build`, which does not inherit this process environment.

if(EXISTS "/usr/lib/kanso/kanso-jobs")
	execute_process(
		COMMAND /usr/lib/kanso/kanso-jobs
		OUTPUT_VARIABLE KANSO_SDK_JOBS
		OUTPUT_STRIP_TRAILING_WHITESPACE
	)
else()
	set(KANSO_SDK_JOBS "1")
endif()

set(CMAKE_BUILD_PARALLEL_LEVEL "${KANSO_SDK_JOBS}" CACHE STRING
	"Kanso SDK: one job per 1.5 GiB of RAM, capped at nproc")
set(ENV{CMAKE_BUILD_PARALLEL_LEVEL} "${KANSO_SDK_JOBS}")

set(CMAKE_C_FLAGS_INIT "-march=x86-64 -mtune=generic")
set(CMAKE_CXX_FLAGS_INIT "-march=x86-64 -mtune=generic")
