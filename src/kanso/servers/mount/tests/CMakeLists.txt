find_package(PkgConfig REQUIRED)
pkg_check_modules(BLKID REQUIRED blkid)
find_package(Threads REQUIRED)

add_executable(mount_scan_tests
	MountScanTest.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/../mount_util.cpp
)
target_include_directories(mount_scan_tests PRIVATE
	${CMAKE_CURRENT_SOURCE_DIR}/..
	${BLKID_INCLUDE_DIRS}
	${KANSO_SOURCE_DIR}/libs/include/flat
	${KANSO_SOURCE_DIR}/libs/libkanso
)
target_compile_features(mount_scan_tests PRIVATE cxx_std_17)
target_compile_options(mount_scan_tests PRIVATE -Wno-multichar)
target_compile_definitions(mount_scan_tests PRIVATE
	MOUNT_FIXTURE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/fixtures"
)
target_link_libraries(mount_scan_tests PRIVATE
	kanso_be
	kanso
	${BLKID_LIBRARIES}
	GTest::gtest_main
	Threads::Threads
)
include(GoogleTest)
gtest_discover_tests(mount_scan_tests)

# Not a test. The guest script runs this on the host to seed a private
# rootfs. It is not installed into the image.
add_executable(mount_settings_seed
	${CMAKE_CURRENT_SOURCE_DIR}/../mount_settings_seed.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/../mount_util.cpp
)
target_include_directories(mount_settings_seed PRIVATE
	${CMAKE_CURRENT_SOURCE_DIR}/..
	${BLKID_INCLUDE_DIRS}
	${KANSO_SOURCE_DIR}/libs/include/flat
)
target_compile_features(mount_settings_seed PRIVATE cxx_std_17)
target_compile_options(mount_settings_seed PRIVATE -Wno-multichar)
target_link_libraries(mount_settings_seed PRIVATE
	kanso_be
	kanso
	${BLKID_LIBRARIES}
	Threads::Threads
)
