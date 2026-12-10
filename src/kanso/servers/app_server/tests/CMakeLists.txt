add_executable(kanso_app_server_tests
	LinuxFBInputTest.cpp
	WindowOrderTest.cpp
)
target_link_libraries(kanso_app_server_tests PRIVATE
	kanso_app_server
	kanso_hw
	kanso_interface
	kanso
	GTest::gtest_main
)
target_link_options(kanso_app_server_tests PRIVATE
	-Wl,--unresolved-symbols=ignore-in-object-files
)
target_compile_features(kanso_app_server_tests PRIVATE cxx_std_17)
include(GoogleTest)
gtest_discover_tests(kanso_app_server_tests)

# Same link as kanso_app_server_tests: the static archive still has
# references this test does not call.
add_executable(kanso_font_tests FontRenderTest.cpp)
target_link_libraries(kanso_font_tests PRIVATE
	kanso_app_server
	kanso_hw
	kanso_interface
	kanso
	GTest::gtest
)
target_link_options(kanso_font_tests PRIVATE
	-Wl,--unresolved-symbols=ignore-in-object-files
)
target_compile_features(kanso_font_tests PRIVATE cxx_std_17)
gtest_discover_tests(kanso_font_tests)
