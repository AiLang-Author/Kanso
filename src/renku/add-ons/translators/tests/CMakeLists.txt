find_package(Threads REQUIRED)

add_executable(translator_tests TranslatorTests.cpp)
target_compile_features(translator_tests PRIVATE cxx_std_17)
target_compile_options(translator_tests PRIVATE -Wno-multichar)
target_compile_definitions(translator_tests PRIVATE
	RENKU_TRANSLATORS_DIR="${RENKU_TRANSLATORS_DIR}"
	RENKU_TRANSLATOR_FIXTURES="${CMAKE_CURRENT_SOURCE_DIR}/fixtures")
target_include_directories(translator_tests PRIVATE
	${RENKU_SOURCE_DIR}/libs/include/flat)
target_link_libraries(translator_tests PRIVATE
	renku_be
	renku_translation_so
	renku
	GTest::gtest_main
	Threads::Threads)
get_property(translator_targets GLOBAL PROPERTY RENKU_TRANSLATOR_TARGETS)
if(translator_targets)
	add_dependencies(translator_tests ${translator_targets})
endif()
include(GoogleTest)
gtest_discover_tests(translator_tests DISCOVERY_MODE PRE_TEST)
