file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp")
list(FILTER SOURCES EXCLUDE REGEX "/_deferred/")
add_library(kanso_shared STATIC ${SOURCES})
target_include_directories(kanso_shared PRIVATE
	${KANSO_SOURCE_DIR}/libs/include/flat
	${CMAKE_CURRENT_SOURCE_DIR}
	${KANSO_SOURCE_DIR}/kits/support
	${KANSO_SOURCE_DIR}/kits/app
	${KANSO_SOURCE_DIR}/kits
)
kanso_configure_kit(kanso_shared)
# Link the kits whose headers this code uses, once those targets exist.
# When this directory is added before interface, the targets are not defined yet.
if(TARGET kanso_interface)
	target_link_libraries(kanso_shared PUBLIC
		kanso_interface kanso_locale kanso_translation)
endif()
