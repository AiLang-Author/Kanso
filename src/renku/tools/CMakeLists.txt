function(renku_tool name)
	add_executable(${name} ${name}.cpp)
	target_link_libraries(${name} PRIVATE renku_hw)
	target_compile_features(${name} PRIVATE cxx_std_17)
	target_compile_options(${name} PRIVATE -Wall -Wextra)
endfunction()

renku_tool(renku-fbtest)
renku_tool(renku-evtest)
renku_tool(renku-hwdemo)

add_executable(renku-coldplug renku-coldplug.c)
target_compile_options(renku-coldplug PRIVATE -Wall -Wextra)
if(RENKU_BUILD_TESTS AND NOT CMAKE_CROSSCOMPILING)
	add_test(NAME gl_coldplug
		COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/coldplug_test.sh
			$<TARGET_FILE:renku-coldplug>)
endif()

