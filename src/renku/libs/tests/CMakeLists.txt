add_executable(errors_test errors_test.cpp)
target_include_directories(errors_test PRIVATE ${RENKU_SOURCE_DIR}/libs/include/flat)
add_test(NAME errors_test COMMAND errors_test)
