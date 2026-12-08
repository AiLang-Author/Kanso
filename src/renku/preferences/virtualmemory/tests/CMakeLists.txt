add_executable(renku_virtualmemory_tests
	ProcSwapsTest.cpp
	../ProcSwaps.cpp
)
target_include_directories(renku_virtualmemory_tests PRIVATE
	${CMAKE_CURRENT_SOURCE_DIR}/..
)
target_link_libraries(renku_virtualmemory_tests PRIVATE GTest::gtest_main)
target_compile_features(renku_virtualmemory_tests PRIVATE cxx_std_17)
include(GoogleTest)
gtest_discover_tests(renku_virtualmemory_tests)
