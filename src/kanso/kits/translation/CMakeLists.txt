file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp")
add_library(kanso_translation STATIC ${SOURCES})
target_include_directories(kanso_translation PRIVATE
	${KANSO_SOURCE_DIR}/libs/include/flat
	${CMAKE_CURRENT_SOURCE_DIR}
	${KANSO_SOURCE_DIR}/kits/support
	${KANSO_SOURCE_DIR}/kits/app
	${KANSO_SOURCE_DIR}/libs/libkanso
)
kanso_configure_kit(kanso_translation)
target_link_libraries(kanso_translation PUBLIC kanso_interface kanso_textencoding)
