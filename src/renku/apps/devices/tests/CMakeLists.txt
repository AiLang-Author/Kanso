add_executable(renku_devices_tests
	SysfsDevicesTest.cpp
	../SysfsDevices.cpp
)
target_include_directories(renku_devices_tests PRIVATE
	${CMAKE_CURRENT_SOURCE_DIR}/..
)
target_link_libraries(renku_devices_tests PRIVATE GTest::gtest_main)
target_compile_features(renku_devices_tests PRIVATE cxx_std_17)
target_compile_definitions(renku_devices_tests PRIVATE
	APPS2_SYSFS_FIXTURE="${CMAKE_CURRENT_SOURCE_DIR}/fixture")
include(GoogleTest)
gtest_discover_tests(renku_devices_tests)
