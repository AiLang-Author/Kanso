add_executable(renku_app_server_tests
	LinuxFBInputTest.cpp
	WindowOrderTest.cpp
)
target_link_libraries(renku_app_server_tests PRIVATE
	renku_app_server
	renku_hw
	renku_interface
	renku
	GTest::gtest_main
)
target_link_options(renku_app_server_tests PRIVATE
	-Wl,--unresolved-symbols=ignore-in-object-files
)
target_compile_features(renku_app_server_tests PRIVATE cxx_std_17)
include(GoogleTest)
gtest_discover_tests(renku_app_server_tests)

# Same link as renku_app_server_tests: the static archive still has
# references this test does not call.
add_executable(renku_font_tests FontRenderTest.cpp)
target_link_libraries(renku_font_tests PRIVATE
	renku_app_server
	renku_hw
	renku_interface
	renku
	GTest::gtest
)
target_link_options(renku_font_tests PRIVATE
	-Wl,--unresolved-symbols=ignore-in-object-files
)
target_compile_features(renku_font_tests PRIVATE cxx_std_17)
gtest_discover_tests(renku_font_tests)
