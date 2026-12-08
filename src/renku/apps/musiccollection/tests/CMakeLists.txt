add_executable(renku_musiccollection_tests
	AudioWalkTest.cpp
	../AudioWalk.cpp
)
target_include_directories(renku_musiccollection_tests PRIVATE
	${CMAKE_CURRENT_SOURCE_DIR}/..
)
target_link_libraries(renku_musiccollection_tests PRIVATE GTest::gtest_main)
target_compile_features(renku_musiccollection_tests PRIVATE cxx_std_17)
include(GoogleTest)
gtest_discover_tests(renku_musiccollection_tests)
