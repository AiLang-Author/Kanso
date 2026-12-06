add_library(renku_hw STATIC
	PixelConvert.cpp
	FBDevice.cpp
	ConsoleGuard.cpp
	KeyMap.cpp
	EventAssembler.cpp
	EvdevDevice.cpp
	InputManager.cpp
)
target_include_directories(renku_hw PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_features(renku_hw PUBLIC cxx_std_17)
target_compile_options(renku_hw PRIVATE -Wall -Wextra)

if(RENKU_BUILD_TESTS)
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

	add_executable(renku_hw_tests
		tests/PixelConvertTest.cpp
		tests/KeyMapTest.cpp
		tests/EventAssemblerTest.cpp
		tests/PointerTrackerTest.cpp
		tests/EvdevDrainTest.cpp
	)
	target_link_libraries(renku_hw_tests PRIVATE renku_hw GTest::gtest_main)
	target_compile_features(renku_hw_tests PRIVATE cxx_std_17)
	target_compile_options(renku_hw_tests PRIVATE -Wall -Wextra)
	include(GoogleTest)
	gtest_discover_tests(renku_hw_tests)
endif()
