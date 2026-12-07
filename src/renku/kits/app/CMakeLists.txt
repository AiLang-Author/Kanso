file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp")
add_library(renku_app STATIC ${SOURCES})
target_include_directories(renku_app PRIVATE
	${RENKU_SOURCE_DIR}/libs/include/flat
	${CMAKE_CURRENT_SOURCE_DIR}
	${RENKU_SOURCE_DIR}/kits/support
	${RENKU_SOURCE_DIR}/kits/app
	${RENKU_SOURCE_DIR}/libs/librenku
)
renku_configure_kit(renku_app)
target_compile_options(renku_app PRIVATE -Waddress-of-packed-member)
target_link_libraries(renku_app PUBLIC renku_support renku_storage)
