find_package(PkgConfig REQUIRED)
pkg_check_modules(LIBDRM REQUIRED libdrm)

add_library(renku_hw STATIC
	PixelConvert.cpp
	FramebufferPick.cpp
	FBDevice.cpp
	ConsoleGuard.cpp
	DRMPick.cpp
	DRMDevice.cpp
	KeyMap.cpp
	EventAssembler.cpp
	EvdevDevice.cpp
	InputManager.cpp
)
target_include_directories(renku_hw PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_include_directories(renku_hw PRIVATE ${LIBDRM_INCLUDE_DIRS})
target_link_libraries(renku_hw PUBLIC ${LIBDRM_LIBRARIES})
target_compile_features(renku_hw PUBLIC cxx_std_17)
target_compile_options(renku_hw PRIVATE -Wall -Wextra)
# The link probe links this archive into a shared object. The objects have
# to be position-independent or that link fails on R_X86_64_PC32.
set_target_properties(renku_hw PROPERTIES POSITION_INDEPENDENT_CODE ON)

if(RENKU_BUILD_TESTS)
	add_executable(renku_hw_tests
		tests/PixelConvertTest.cpp
		tests/FramebufferModeTest.cpp
		tests/KeyMapTest.cpp
		tests/EventAssemblerTest.cpp
		tests/PointerTrackerTest.cpp
		tests/EvdevDrainTest.cpp
		tests/HW_HardwareTest.cpp
	)
	target_link_libraries(renku_hw_tests PRIVATE renku_hw GTest::gtest_main)
	target_compile_definitions(renku_hw_tests PRIVATE
		RENKU_FIRST_NIC="${CMAKE_SOURCE_DIR}/scripts/renku-first-nic.sh"
		RENKU_INSTALL="${CMAKE_SOURCE_DIR}/scripts/renku-install.sh")
	target_compile_features(renku_hw_tests PRIVATE cxx_std_17)
	target_compile_options(renku_hw_tests PRIVATE -Wall -Wextra)
	include(GoogleTest)
	gtest_discover_tests(renku_hw_tests)
endif()
