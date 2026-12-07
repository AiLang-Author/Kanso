add_executable(trk_tests
	trk_tests.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/../RenkuPause.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/../RenkuTrash.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/../RenkuVolumes.cpp
)
target_include_directories(trk_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/..)
target_compile_features(trk_tests PRIVATE cxx_std_17)
target_compile_options(trk_tests PRIVATE -std=c++17 -Wno-multichar)
find_package(Threads REQUIRED)
target_link_libraries(trk_tests PRIVATE GTest::gtest_main Threads::Threads)
include(GoogleTest)
gtest_discover_tests(trk_tests)
