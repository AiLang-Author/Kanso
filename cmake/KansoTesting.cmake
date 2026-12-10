# Google Test for every Kanso test target. An installed GTest wins (Buildroot
# builds offline and provides one); otherwise it is fetched once here, before
# any subdirectory needs it.
find_package(GTest CONFIG QUIET)
if(NOT TARGET GTest::gtest_main)
	include(FetchContent)
	if(POLICY CMP0135)
		cmake_policy(SET CMP0135 NEW)
	endif()
	set(BUILD_GMOCK OFF CACHE BOOL "" FORCE)
	set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
	FetchContent_Declare(
		googletest
		URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.tar.gz
		URL_HASH SHA256=7b42b4d6ed48810c5362c265a17faebe90dc2373c885e5216439d37927f02926
	)
	FetchContent_MakeAvailable(googletest)
endif()
include(GoogleTest)
# List tests when ctest runs, not at build time: cross-compiled test binaries
# (Buildroot) must not be executed on the build host.
set(CMAKE_GTEST_DISCOVER_TESTS_DISCOVERY_MODE PRE_TEST)
