add_executable(media_ring_tests
	ConnectionRingTest.cpp
	MixPeriodTest.cpp
	DeviceClockTest.cpp
	../ConnectionRing.cpp
	../MixPeriod.cpp
	../WavPcm.cpp
	../DeviceClock.cpp
)
target_include_directories(media_ring_tests PRIVATE
	${CMAKE_CURRENT_SOURCE_DIR}/..
	${RENKU_SOURCE_DIR}/libs/include/flat
	${RENKU_SOURCE_DIR}/libs/librenku
)
target_link_libraries(media_ring_tests PRIVATE renku GTest::gtest_main)
target_compile_options(media_ring_tests PRIVATE -Wno-multichar)
set_target_properties(media_ring_tests PROPERTIES
	CXX_STANDARD 17
	CXX_STANDARD_REQUIRED ON
)
gtest_discover_tests(media_ring_tests DISCOVERY_MODE PRE_TEST)
