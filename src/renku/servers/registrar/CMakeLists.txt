file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp")
list(FILTER SOURCES EXCLUDE REGEX "/tests/")
list(FILTER SOURCES EXCLUDE REGEX "/main\\.cpp$")

add_library(renku_registrar STATIC ${SOURCES})
target_include_directories(renku_registrar PRIVATE
	${RENKU_SOURCE_DIR}/libs/include/flat
	${CMAKE_CURRENT_SOURCE_DIR}
	${CMAKE_CURRENT_SOURCE_DIR}/mime
	${RENKU_SOURCE_DIR}/kits/support
	${RENKU_SOURCE_DIR}/kits/app
)
renku_configure_kit(renku_registrar)
target_link_libraries(renku_registrar PUBLIC
	renku_app
	renku_interface
	renku_storage
	renku_shared
	renku_locale
)

if(RENKU_LINK_PROGRAMS)
	add_executable(renku_registrar_bin main.cpp)
	set_target_properties(renku_registrar_bin PROPERTIES OUTPUT_NAME registrar)
	renku_add_resources(renku_registrar_bin registrar.rdef)
endif()
