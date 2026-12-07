# Tests are shared libraries opened RTLD_LAZY. Linking them into a normal
# executable fails: the other kits still reference symbols owned by lanes
# that have not landed, and the dynamic loader rejects an executable with
# those relocations. GTest is a static archive; it has to be PIC to land
# in that library.
if(TARGET gtest)
	set_target_properties(gtest PROPERTIES POSITION_INDEPENDENT_CODE ON)
endif()

# driver_settings.cpp is the librenku parser BNetworkSettings already calls.
# The test libraries do not link librenku, so this one file is compiled in.
set(_renku_driver_settings
	${RENKU_SOURCE_DIR}/libs/librenku/compat/driver_settings.cpp)

add_library(renku_network_tests SHARED
	HostTest.cpp
	AddressTest.cpp
	WpaTest.cpp
	TlsTest.cpp
	StatsTest.cpp
	WirelessServerTest.cpp
	RunTests.cpp
	LoadStubs.cpp
	${_renku_driver_settings}
)
add_library(renku_network_netns_tests SHARED
	NetnsTest.cpp
	ServerTest.cpp
	RunTests.cpp
	LoadStubs.cpp
	${_renku_driver_settings}
)

set(_renku_network_test_includes
	${RENKU_SOURCE_DIR}/libs/include/flat
	${RENKU_SOURCE_DIR}/kits/network/libnetapi
	${RENKU_SOURCE_DIR}/kits/support
	${RENKU_SOURCE_DIR}/kits/app
)

foreach(_target renku_network_tests renku_network_netns_tests)
	target_link_libraries(${_target} PRIVATE renku_network renku_net_server GTest::gtest)
	target_include_directories(${_target} PRIVATE ${_renku_network_test_includes})
	target_compile_features(${_target} PRIVATE cxx_std_17)
	target_compile_options(${_target} PRIVATE -Wno-multichar)
	target_link_options(${_target} PRIVATE
		-Wl,--allow-shlib-undefined
		-Wl,-z,lazy
		-Wl,--version-script=${CMAKE_CURRENT_SOURCE_DIR}/libbe.versions)
endforeach()

function(renku_network_test_runner runner library)
	add_executable(${runner} runner.cpp)
	target_compile_features(${runner} PRIVATE cxx_std_17)
	target_compile_definitions(${runner} PRIVATE
		RENKU_TEST_LIB="$<TARGET_FILE:${library}>")
	target_link_libraries(${runner} PRIVATE ${CMAKE_DL_LIBS})
	add_dependencies(${runner} ${library})
endfunction()

renku_network_test_runner(renku_network_test_runner renku_network_tests)
renku_network_test_runner(renku_network_netns_runner renku_network_netns_tests)

include(GoogleTest)
gtest_discover_tests(renku_network_test_runner
	PROPERTIES ENVIRONMENT "LD_LIBRARY_PATH=${CMAKE_BINARY_DIR}/src/renku/kits/network/tests"
)

# The netns runner must not be discovered: ctest would run it on the host
# network. run-netns.sh enters a private namespace or skips.
add_test(NAME NET_netns
	COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/run-netns.sh
		$<TARGET_FILE:renku_network_netns_runner>)
