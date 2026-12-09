add_executable(gl_kit_tests GLViewTest.cpp)
target_include_directories(gl_kit_tests PRIVATE
	${RENKU_SOURCE_DIR}/libs/include/flat)
target_compile_features(gl_kit_tests PRIVATE cxx_std_17)
target_link_libraries(gl_kit_tests PRIVATE
	renku_opengl renku_be renku
	${RENKU_MESA_GL} ${RENKU_MESA_EGL}
	GTest::gtest_main)
gtest_discover_tests(gl_kit_tests PROPERTIES LABELS gl)
