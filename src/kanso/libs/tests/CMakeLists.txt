add_executable(errors_test errors_test.cpp)
target_include_directories(errors_test PRIVATE ${KANSO_SOURCE_DIR}/libs/include/flat)
add_test(NAME errors_test COMMAND errors_test)

add_executable(types_test types_test.cpp)
target_include_directories(types_test PRIVATE ${KANSO_SOURCE_DIR}/libs/include/flat)
add_test(NAME types_test COMMAND types_test)
