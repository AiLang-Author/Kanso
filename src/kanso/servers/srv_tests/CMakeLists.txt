find_package(Threads REQUIRED)

add_executable(kanso_srv_tests
	${KANSO_SOURCE_DIR}/servers/registrar/tests/InitControlTest.cpp
	${KANSO_SOURCE_DIR}/servers/registrar/tests/TeamWatchTest.cpp
	${KANSO_SOURCE_DIR}/servers/input_server/tests/EvdevTranslateTest.cpp
)
target_include_directories(kanso_srv_tests PRIVATE
	${KANSO_SOURCE_DIR}/libs/include
	${KANSO_SOURCE_DIR}/libs/include/flat
	${KANSO_SOURCE_DIR}/servers/registrar
	${KANSO_SOURCE_DIR}/servers/input_server
	${KANSO_SOURCE_DIR}/libs/hw
)
target_compile_features(kanso_srv_tests PRIVATE cxx_std_17)
target_compile_options(kanso_srv_tests PRIVATE -Wno-multichar)
target_link_libraries(kanso_srv_tests PRIVATE
	kanso_registrar
	kanso_input_server
	GTest::gtest_main
	Threads::Threads
)
include(GoogleTest)
gtest_discover_tests(kanso_srv_tests)
