function(kanso_tool name)
	add_executable(${name} ${name}.cpp)
	target_link_libraries(${name} PRIVATE kanso_hw)
	target_compile_features(${name} PRIVATE cxx_std_17)
	target_compile_options(${name} PRIVATE -Wall -Wextra)
endfunction()

kanso_tool(kanso-fbtest)
kanso_tool(kanso-evtest)
kanso_tool(kanso-hwdemo)

add_executable(kanso-coldplug kanso-coldplug.c)
target_compile_options(kanso-coldplug PRIVATE -Wall -Wextra)
if(KANSO_BUILD_TESTS AND NOT CMAKE_CROSSCOMPILING)
	add_test(NAME gl_coldplug
		COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/coldplug_test.sh
			$<TARGET_FILE:kanso-coldplug>)
endif()

