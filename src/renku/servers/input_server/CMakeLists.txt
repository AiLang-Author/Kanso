file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp")
list(FILTER SOURCES EXCLUDE REGEX "/tests/")
list(FILTER SOURCES EXCLUDE REGEX "/main\\.cpp$")

add_library(renku_input_server STATIC ${SOURCES})
target_include_directories(renku_input_server PRIVATE
	${RENKU_SOURCE_DIR}/libs/include/flat
	${CMAKE_CURRENT_SOURCE_DIR}
	${CMAKE_CURRENT_SOURCE_DIR}/include
	${RENKU_SOURCE_DIR}/libs/hw
	${RENKU_SOURCE_DIR}/kits/support
	${RENKU_SOURCE_DIR}/kits/app
)
renku_configure_kit(renku_input_server)
target_link_libraries(renku_input_server PUBLIC
	renku_app
	renku_interface
	renku_storage
	renku_shared
	renku_hw
)

if(RENKU_LINK_PROGRAMS)
	add_executable(renku_input_server_bin main.cpp)
	target_link_libraries(renku_input_server_bin PRIVATE renku_input_server)
	set_target_properties(renku_input_server_bin PROPERTIES OUTPUT_NAME input_server)
endif()
