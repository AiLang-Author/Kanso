file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp")
list(FILTER SOURCES EXCLUDE REGEX "/tests/")
add_library(kanso_storage STATIC ${SOURCES})
target_include_directories(kanso_storage PRIVATE
	${KANSO_SOURCE_DIR}/libs/include/flat
	${CMAKE_CURRENT_SOURCE_DIR}
	${KANSO_SOURCE_DIR}/kits/support
	${KANSO_SOURCE_DIR}/kits/app
	${KANSO_SOURCE_DIR}/libs/libkanso
)
kanso_configure_kit(kanso_storage)
target_link_libraries(kanso_storage PUBLIC kanso_support)
