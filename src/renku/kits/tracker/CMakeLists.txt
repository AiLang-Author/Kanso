file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp")
list(FILTER SOURCES EXCLUDE REGEX "/tests/")
add_library(renku_tracker STATIC ${SOURCES})
target_include_directories(renku_tracker
	PUBLIC
		${CMAKE_CURRENT_SOURCE_DIR}
		${RENKU_SOURCE_DIR}/libs/include/flat
	PRIVATE
		${RENKU_SOURCE_DIR}/kits/support
		${RENKU_SOURCE_DIR}/kits/storage
		${RENKU_SOURCE_DIR}/kits/app
		${RENKU_SOURCE_DIR}/kits/interface
		${RENKU_SOURCE_DIR}/kits/shared
)
target_compile_definitions(renku_tracker PRIVATE _SUPPORTS_RESOURCES=1)
renku_configure_kit(renku_tracker)
target_link_libraries(renku_tracker PUBLIC
	renku_interface renku_shared renku_locale renku_translation)
