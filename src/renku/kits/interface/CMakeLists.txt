file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp")
add_library(renku_interface STATIC ${SOURCES})
target_include_directories(renku_interface PRIVATE
	${RENKU_SOURCE_DIR}/libs/include/flat
	${CMAKE_CURRENT_SOURCE_DIR}
	${RENKU_SOURCE_DIR}/kits/support
	${RENKU_SOURCE_DIR}/kits/app
	${HAIKU_SOURCE_DIR}/src/kits/interface/layouter
	${HAIKU_SOURCE_DIR}/src/kits/interface/textview_support
)
renku_configure_kit(renku_interface)
target_link_libraries(renku_interface PUBLIC renku_app)
