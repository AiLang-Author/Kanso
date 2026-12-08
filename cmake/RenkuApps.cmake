# renku_port_program(<target> [OUTPUT_NAME name] [LIBS ...] [RDEFS ...]
#                    [DEFINES ...] [EXCLUDE name...])
#
# Build a Haiku application or preference the way Terminal is built:
# a static archive for the link probe (main renamed so it is not a second
# entry point) and, when RENKU_LINK_PROGRAMS is on, the executable.
# Called from the directory that owns the sources. renku_finish_ported_apps()
# in RenkuShared.cmake links the executables after renku_program() exists.

function(renku_port_program target)
	cmake_parse_arguments(APP "" "OUTPUT_NAME" "LIBS;RDEFS;DEFINES;EXCLUDE" ${ARGN})

	file(GLOB_RECURSE sources CONFIGURE_DEPENDS
		"${CMAKE_CURRENT_SOURCE_DIR}/*.cpp"
		"${CMAKE_CURRENT_SOURCE_DIR}/*.c")
	list(FILTER sources EXCLUDE REGEX "/tests/")
	foreach(ex IN LISTS APP_EXCLUDE)
		list(FILTER sources EXCLUDE REGEX "/${ex}$")
	endforeach()
	if(NOT sources)
		message(FATAL_ERROR "renku_port_program(${target}): no sources")
	endif()

	string(MAKE_C_IDENTIFIER "renku_skip_${target}" skip_main)
	set(archive "renku_port_${target}")
	set(includes
		${RENKU_SOURCE_DIR}/libs/include/flat
		${CMAKE_CURRENT_SOURCE_DIR}
		${RENKU_SOURCE_DIR}/kits/support
		${RENKU_SOURCE_DIR}/kits/app
		${RENKU_SOURCE_DIR}/kits/interface
		${RENKU_SOURCE_DIR}/kits/storage
		${RENKU_SOURCE_DIR}/kits/locale
		${RENKU_SOURCE_DIR}/kits/textencoding
		${RENKU_SOURCE_DIR}/kits/shared
		${RENKU_SOURCE_DIR}/kits/translation
		${RENKU_SOURCE_DIR}/kits/tracker
		${RENKU_SOURCE_DIR}/kits/network
		${RENKU_SOURCE_DIR}/kits/media
		${RENKU_SOURCE_DIR}/libs/librenku
	)

	add_library(${archive} STATIC ${sources})
	target_include_directories(${archive} PRIVATE ${includes})
	target_compile_definitions(${archive} PRIVATE
		"main=${skip_main}"
		${APP_DEFINES})
	renku_configure_kit(${archive})

	if(NOT RENKU_LINK_PROGRAMS)
		return()
	endif()

	add_executable(${target} ${sources})
	target_include_directories(${target} PRIVATE ${includes})
	if(APP_DEFINES)
		target_compile_definitions(${target} PRIVATE ${APP_DEFINES})
	endif()
	renku_configure_kit(${target})
	if(APP_OUTPUT_NAME)
		set_target_properties(${target} PROPERTIES
			OUTPUT_NAME "${APP_OUTPUT_NAME}")
	endif()
	set_property(TARGET ${target} PROPERTY RENKU_EXTRA_LIBS "${APP_LIBS}")
	set_property(GLOBAL APPEND PROPERTY RENKU_PORTED_APPS "${target}")

	if(NOT APP_RDEFS)
		file(GLOB APP_RDEFS CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.rdef")
	endif()
	if(APP_RDEFS)
		renku_add_resources(${target} ${APP_RDEFS})
	endif()
endfunction()

function(renku_finish_ported_apps)
	get_property(apps GLOBAL PROPERTY RENKU_PORTED_APPS)
	if(NOT apps)
		return()
	endif()
	foreach(app IN LISTS apps)
		renku_program(${app})
		get_target_property(extra ${app} RENKU_EXTRA_LIBS)
		if(extra STREQUAL "extra-NOTFOUND")
			set(extra "")
		endif()
		target_link_libraries(${app} PRIVATE ${extra} renku_be renku)
	endforeach()
endfunction()
