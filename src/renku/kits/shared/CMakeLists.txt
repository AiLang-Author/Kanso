file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp")
list(FILTER SOURCES EXCLUDE REGEX "/_deferred/")
add_library(renku_shared STATIC ${SOURCES})
target_include_directories(renku_shared PRIVATE
	${RENKU_SOURCE_DIR}/libs/include/flat
	${CMAKE_CURRENT_SOURCE_DIR}
	${RENKU_SOURCE_DIR}/kits/support
	${RENKU_SOURCE_DIR}/kits/app
	${RENKU_SOURCE_DIR}/kits
)
renku_configure_kit(renku_shared)
# Link the kits whose headers this code uses, once those targets exist.
# When this directory is added before interface, the targets are not defined yet.
if(TARGET renku_interface)
	target_link_libraries(renku_shared PUBLIC
		renku_interface renku_locale renku_translation)
endif()
