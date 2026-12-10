add_executable(kanso_virtualmemory_tests
	ProcSwapsTest.cpp
	../ProcSwaps.cpp
)
target_include_directories(kanso_virtualmemory_tests PRIVATE
	${CMAKE_CURRENT_SOURCE_DIR}/..
)
target_link_libraries(kanso_virtualmemory_tests PRIVATE GTest::gtest_main)
target_compile_features(kanso_virtualmemory_tests PRIVATE cxx_std_17)
include(GoogleTest)
gtest_discover_tests(kanso_virtualmemory_tests)
