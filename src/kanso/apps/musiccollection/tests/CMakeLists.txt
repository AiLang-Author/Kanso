add_executable(kanso_musiccollection_tests
	AudioWalkTest.cpp
	../AudioWalk.cpp
)
target_include_directories(kanso_musiccollection_tests PRIVATE
	${CMAKE_CURRENT_SOURCE_DIR}/..
)
target_link_libraries(kanso_musiccollection_tests PRIVATE GTest::gtest_main)
target_compile_features(kanso_musiccollection_tests PRIVATE cxx_std_17)
include(GoogleTest)
gtest_discover_tests(kanso_musiccollection_tests)
