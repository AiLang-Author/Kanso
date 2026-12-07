file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp")
add_library(renku_translation STATIC ${SOURCES})
target_include_directories(renku_translation PRIVATE
	${RENKU_SOURCE_DIR}/libs/include/flat
	${CMAKE_CURRENT_SOURCE_DIR}
	${RENKU_SOURCE_DIR}/kits/support
	${RENKU_SOURCE_DIR}/kits/app
	${RENKU_SOURCE_DIR}/libs/librenku
)
renku_configure_kit(renku_translation)
target_link_libraries(renku_translation PUBLIC renku_interface renku_textencoding)
