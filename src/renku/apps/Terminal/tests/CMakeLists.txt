add_executable(renku_terminal_tests
	ShellTest.cpp
	PauseTest.cpp
)
target_include_directories(renku_terminal_tests PRIVATE
	${CMAKE_CURRENT_SOURCE_DIR}/..
	${RENKU_SOURCE_DIR}/libs/include/flat
)
target_link_libraries(renku_terminal_tests PRIVATE
	renku_terminal
	renku
	GTest::gtest_main
)
target_compile_features(renku_terminal_tests PRIVATE cxx_std_17)
target_link_options(renku_terminal_tests PRIVATE -Wl,--gc-sections)
include(GoogleTest)
gtest_discover_tests(renku_terminal_tests)
