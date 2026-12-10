file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp")
list(FILTER SOURCES EXCLUDE REGEX "/tests/")
add_library(kanso_tracker STATIC ${SOURCES})
target_include_directories(kanso_tracker
	PUBLIC
		${CMAKE_CURRENT_SOURCE_DIR}
		${KANSO_SOURCE_DIR}/libs/include/flat
	PRIVATE
		${KANSO_SOURCE_DIR}/kits/support
		${KANSO_SOURCE_DIR}/kits/storage
		${KANSO_SOURCE_DIR}/kits/app
		${KANSO_SOURCE_DIR}/kits/interface
		${KANSO_SOURCE_DIR}/kits/shared
)
target_compile_definitions(kanso_tracker PRIVATE _SUPPORTS_RESOURCES=1)
kanso_configure_kit(kanso_tracker)
target_link_libraries(kanso_tracker PUBLIC
	kanso_interface kanso_shared kanso_locale kanso_translation)
