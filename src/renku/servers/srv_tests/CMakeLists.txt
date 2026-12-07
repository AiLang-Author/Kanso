find_package(Threads REQUIRED)

add_executable(renku_srv_tests
	${RENKU_SOURCE_DIR}/servers/registrar/tests/InitControlTest.cpp
	${RENKU_SOURCE_DIR}/servers/registrar/tests/TeamWatchTest.cpp
	${RENKU_SOURCE_DIR}/servers/input_server/tests/EvdevTranslateTest.cpp
)
target_include_directories(renku_srv_tests PRIVATE
	${RENKU_SOURCE_DIR}/libs/include
	${RENKU_SOURCE_DIR}/libs/include/flat
	${RENKU_SOURCE_DIR}/servers/registrar
	${RENKU_SOURCE_DIR}/servers/input_server
	${RENKU_SOURCE_DIR}/libs/hw
)
target_compile_features(renku_srv_tests PRIVATE cxx_std_17)
target_compile_options(renku_srv_tests PRIVATE -Wno-multichar)
target_link_libraries(renku_srv_tests PRIVATE
	renku_registrar
	renku_input_server
	GTest::gtest_main
	Threads::Threads
)
include(GoogleTest)
gtest_discover_tests(renku_srv_tests)
