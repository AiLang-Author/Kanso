# librenku: Renku's replacement for Haiku's libroot. Implements the Haiku
# kernel-facing API (OS.h, image.h, fs_attr.h, _kern_* ...) on Linux + glibc.
#
# One subdirectory per lane. Each lane owns its directory and its tests; the
# globs below pick up new files, so lanes never edit this file to add sources.
#   core/    shared infrastructure (IdTable, process args)
#   compat/  Bucket 0: existing Haiku libroot code built as-is
#   time/    L1: time, sleep, system info, debugger, misc runtime
#   thread/  L2: threads and teams
#   sync/    L3: semaphores and Haiku private locks
#   image/   L4: add-ons, find_directory/find_paths, local areas (area/)
#   area/    L4: process-local areas (memfd)
#   fs/      L5: _kern_* VFS, attributes, volumes, node monitoring
#   port/    L6: ports and the IPC transport (docs/plan/IPC_TRANSPORT.md)

set(RENKU_LANES core compat time thread sync image area fs port)

set(LIBRENKU_SOURCES)
foreach(lane ${RENKU_LANES})
	file(GLOB_RECURSE lane_sources CONFIGURE_DEPENDS
		${CMAKE_CURRENT_SOURCE_DIR}/${lane}/*.cpp
		${CMAKE_CURRENT_SOURCE_DIR}/${lane}/*.c)
	list(FILTER lane_sources EXCLUDE REGEX "/tests/")
	list(APPEND LIBRENKU_SOURCES ${lane_sources})
endforeach()

add_library(renku SHARED ${LIBRENKU_SOURCES})
set_target_properties(renku PROPERTIES OUTPUT_NAME renku)
target_include_directories(renku
	PUBLIC ${RENKU_SOURCE_DIR}/libs/include/flat
	PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}
	PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/compat/include)
target_compile_features(renku PUBLIC cxx_std_17)
target_compile_options(renku PRIVATE -Wall -Wextra -Wno-multichar)
# Every symbol in librenku must resolve against glibc (or another lane).
target_link_options(renku PRIVATE -Wl,-z,defs)

if(RENKU_BUILD_TESTS AND TARGET GTest::gtest_main)
	file(GLOB_RECURSE LIBRENKU_TESTS CONFIGURE_DEPENDS
		${CMAKE_CURRENT_SOURCE_DIR}/*/tests/*.cpp)
	add_executable(librenku_tests ${LIBRENKU_TESTS})
	target_include_directories(librenku_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
	target_link_libraries(librenku_tests PRIVATE renku GTest::gtest_main)
	target_compile_options(librenku_tests PRIVATE -Wall -Wextra -Wno-multichar)
	include(GoogleTest)
	gtest_discover_tests(librenku_tests)
endif()
