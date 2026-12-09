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

set(RENKU_LANES core compat time thread sync image area fs port device)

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
	# The add-on is its own MODULE. The libbe hook test needs renku_app and
	# stays out until that link succeeds (see image/tests/libbe/).
	# repl/ is repl_kit_tests (it links libbe). probe/ is the ported app.
	list(FILTER LIBRENKU_TESTS EXCLUDE REGEX "/tests/(libbe|addon|repl|probe)/")
	# These link renku_app (or have their own main). They are not librenku sources.
	list(FILTER LIBRENKU_TESTS EXCLUDE REGEX "/port/tests/(IpcKitTest|ipc_helper|LooperTest|ipc_transport_helper|LinkMemfdTest|l6_link_helper)\\.cpp$")
	add_executable(librenku_tests ${LIBRENKU_TESTS})
	target_include_directories(librenku_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
	target_link_libraries(librenku_tests PRIVATE renku GTest::gtest_main)
	target_compile_options(librenku_tests PRIVATE -Wall -Wextra -Wno-multichar)
	include(GoogleTest)
	gtest_discover_tests(librenku_tests)

	# Replicant probe: a real renku_port_program app, not a librenku source.
	# GLOB_RECURSE also matches image/tests/probe and image/tests/repl;
	# the filter above keeps those out of librenku_tests.
	if(RENKU_BUILD_KITS AND RENKU_LINK_PROGRAMS)
		add_subdirectory(image/tests/probe)
	endif()

	# Test helpers are named by file only and found next to the test binary
	# (core/tests/TestPaths.h), so the tests also run installed in the guest.

	# One test add-on. Not part of the library glob (nested past tests/).
	add_library(l4_test_addon MODULE
		${CMAKE_CURRENT_SOURCE_DIR}/image/tests/addon/TestAddOn.cpp)
	set_target_properties(l4_test_addon PROPERTIES
		PREFIX ""
		OUTPUT_NAME l4_test_addon)
	target_include_directories(l4_test_addon PRIVATE
		${RENKU_SOURCE_DIR}/libs/include/flat)
	target_compile_features(l4_test_addon PRIVATE cxx_std_17)
	add_dependencies(librenku_tests l4_test_addon)
	file(GENERATE OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/l4_test_addon_path.h
		CONTENT "#define L4_TEST_ADDON \"$<TARGET_FILE_NAME:l4_test_addon>\"\n")
	target_include_directories(librenku_tests PRIVATE ${CMAKE_CURRENT_BINARY_DIR})

	# Fork/exec peer for SendToPort, sealed memfd, find_port, and uid rejection.
	# Links librenku only. The BMessage tests below cannot.
	add_executable(l6_transport_helper port/tests/ipc_transport_helper.cpp)
	target_include_directories(l6_transport_helper PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
	target_link_libraries(l6_transport_helper PRIVATE renku)
	target_compile_features(l6_transport_helper PRIVATE cxx_std_17)
	target_compile_options(l6_transport_helper PRIVATE -Wall -Wextra -Wno-multichar)
	add_dependencies(librenku_tests l6_transport_helper)
	target_compile_definitions(librenku_tests PRIVATE
		"L6_TRANSPORT_HELPER=\"$<TARGET_FILE_NAME:l6_transport_helper>\"")

	# LinkSender memfd tests. Phase C removed the two area syscalls, so this
	# link is part of the default build. It does not run app_server.
	if(TARGET renku_app AND TARGET renku_interface AND TARGET renku_locale
		AND TARGET renku_shared AND TARGET renku_icon AND TARGET renku_agg)
		set(L6_LINK_INCLUDES
			${CMAKE_CURRENT_SOURCE_DIR}
			${RENKU_SOURCE_DIR}/libs/include/flat
			${RENKU_SOURCE_DIR}/kits/app
			${RENKU_SOURCE_DIR}/kits/support)
		set(L6_LINK_LIBS
			-Wl,--start-group
			renku_interface renku_app renku_storage renku_support
			renku_locale renku_shared renku_icon renku_agg
			-Wl,--end-group
			renku icui18n icuuc icudata)
		add_executable(l6_link_helper port/tests/l6_link_helper.cpp)
		target_include_directories(l6_link_helper PRIVATE ${L6_LINK_INCLUDES})
		target_link_libraries(l6_link_helper PRIVATE ${L6_LINK_LIBS})
		target_compile_features(l6_link_helper PRIVATE cxx_std_17)
		target_compile_options(l6_link_helper PRIVATE -Wall -Wextra -Wno-multichar)

		add_executable(l6_link_tests port/tests/LinkMemfdTest.cpp)
		target_include_directories(l6_link_tests PRIVATE ${L6_LINK_INCLUDES})
		target_compile_definitions(l6_link_tests PRIVATE
			"L6_LINK_HELPER=\"$<TARGET_FILE_NAME:l6_link_helper>\"")
		target_link_libraries(l6_link_tests PRIVATE ${L6_LINK_LIBS} GTest::gtest_main)
		target_compile_features(l6_link_tests PRIVATE cxx_std_17)
		target_compile_options(l6_link_tests PRIVATE -Wall -Wextra -Wno-multichar)
		gtest_discover_tests(l6_link_tests)
		add_dependencies(l6_link_tests l6_link_helper)
	endif()

	# l6_ipc_helper, l6_ipc_tests, and l6_looper_tests stay out of the default
	# build. -DL6_LINK_APP_KIT=ON links the BMessage and BLooper tests.
	option(L6_LINK_APP_KIT "Link L6 BMessage and BLooper tests" OFF)
	if(L6_LINK_APP_KIT AND TARGET renku_app AND TARGET renku_interface
		AND TARGET renku_locale AND TARGET renku_shared AND TARGET renku_icon
		AND TARGET renku_agg)
		set(L6_KIT_INCLUDES
			${CMAKE_CURRENT_SOURCE_DIR}
			${RENKU_SOURCE_DIR}/libs/include/flat
			${RENKU_SOURCE_DIR}/kits/app
			${RENKU_SOURCE_DIR}/kits/support)
		set(L6_KIT_LIBS
			-Wl,--start-group
			renku_interface renku_app renku_storage renku_support
			renku_locale renku_shared renku_icon renku_agg
			-Wl,--end-group
			renku icui18n icuuc icudata)
		add_executable(l6_ipc_helper port/tests/ipc_helper.cpp)
		target_include_directories(l6_ipc_helper PRIVATE ${L6_KIT_INCLUDES})
		target_link_libraries(l6_ipc_helper PRIVATE ${L6_KIT_LIBS})
		target_compile_options(l6_ipc_helper PRIVATE -Wall -Wextra -Wno-multichar)

		add_executable(l6_ipc_tests port/tests/IpcKitTest.cpp)
		target_include_directories(l6_ipc_tests PRIVATE ${L6_KIT_INCLUDES})
		target_compile_definitions(l6_ipc_tests PRIVATE
			"L6_IPC_HELPER=\"$<TARGET_FILE_NAME:l6_ipc_helper>\"")
		target_link_libraries(l6_ipc_tests PRIVATE ${L6_KIT_LIBS} GTest::gtest_main)
		target_compile_options(l6_ipc_tests PRIVATE -Wall -Wextra -Wno-multichar)
		gtest_discover_tests(l6_ipc_tests)

		add_executable(l6_looper_tests port/tests/LooperTest.cpp)
		target_include_directories(l6_looper_tests PRIVATE ${L6_KIT_INCLUDES})
		target_link_libraries(l6_looper_tests PRIVATE ${L6_KIT_LIBS} GTest::gtest_main)
		target_compile_options(l6_looper_tests PRIVATE -Wall -Wextra -Wno-multichar)
		gtest_discover_tests(l6_looper_tests)
	endif()
endif()
