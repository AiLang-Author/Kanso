file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp")
list(FILTER SOURCES EXCLUDE REGEX "/tests/")
list(FILTER SOURCES EXCLUDE REGEX "/main\\.cpp$")

add_library(kanso_registrar STATIC ${SOURCES})
target_include_directories(kanso_registrar PRIVATE
	${KANSO_SOURCE_DIR}/libs/include/flat
	${CMAKE_CURRENT_SOURCE_DIR}
	${CMAKE_CURRENT_SOURCE_DIR}/mime
	${KANSO_SOURCE_DIR}/kits/support
	${KANSO_SOURCE_DIR}/kits/app
)
kanso_configure_kit(kanso_registrar)
target_link_libraries(kanso_registrar PUBLIC
	kanso_app
	kanso_interface
	kanso_storage
	kanso_shared
	kanso_locale
)

if(KANSO_LINK_PROGRAMS)
	add_executable(kanso_registrar_bin main.cpp)
	set_target_properties(kanso_registrar_bin PROPERTIES OUTPUT_NAME registrar)
	kanso_add_resources(kanso_registrar_bin registrar.rdef)
endif()
