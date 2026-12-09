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

# Sound output choice until media_server exists (see the file's comment).
find_package(PkgConfig QUIET)
if(PkgConfig_FOUND)
	pkg_check_modules(RENKU_ALSA alsa)
endif()
if(RENKU_ALSA_FOUND)
	add_executable(renku-audio-route renku-audio-route.c)
	target_compile_options(renku-audio-route PRIVATE -Wall -Wextra)
	target_include_directories(renku-audio-route PRIVATE ${RENKU_ALSA_INCLUDE_DIRS})
	target_link_libraries(renku-audio-route PRIVATE ${RENKU_ALSA_LIBRARIES})
	if(RENKU_BUILD_TESTS AND NOT CMAKE_CROSSCOMPILING)
		add_test(NAME audio_route
			COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/audio_route_test.sh
				$<TARGET_FILE:renku-audio-route>)
	endif()
endif()
