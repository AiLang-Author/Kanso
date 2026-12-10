# kanso_translator(<target> <output_name>
#   SOURCES <cpp>...
#   [UTILS]
#   [PKGS <pkg-config name>...]
#   [LIBS <extra link items>...]
#   [INCLUDES <dir>...]
#   [RESOURCES <rdef>...])
#
# Builds one Kanso translator as a MODULE with no filename suffix, linked
# -z defs. A missing pkg-config package skips that translator with a
# status message. It does not build a stub.

set(KANSO_TRANSLATORS_DIR "${CMAKE_BINARY_DIR}/kanso-addons/Translators")
file(MAKE_DIRECTORY "${KANSO_TRANSLATORS_DIR}")

function(kanso_translator target output_name)
	cmake_parse_arguments(PARSE_ARGV 2 ARG "UTILS" ""
		"SOURCES;PKGS;LIBS;INCLUDES;RESOURCES")
	if(NOT ARG_SOURCES)
		message(FATAL_ERROR "kanso_translator ${output_name}: no sources")
	endif()

	set(pkg_includes)
	set(pkg_libs)
	set(index 0)
	foreach(pkg IN LISTS ARG_PKGS)
		pkg_check_modules(KANSO_TR_${target}_${index} QUIET "${pkg}")
		if(NOT KANSO_TR_${target}_${index}_FOUND)
			message(STATUS
				"Skipping translator ${output_name}: pkg-config did not find ${pkg}")
			return()
		endif()
		list(APPEND pkg_includes ${KANSO_TR_${target}_${index}_INCLUDE_DIRS})
		list(APPEND pkg_libs ${KANSO_TR_${target}_${index}_LIBRARIES})
		math(EXPR index "${index} + 1")
	endforeach()

	set(abs_sources)
	foreach(src IN LISTS ARG_SOURCES)
		if(IS_ABSOLUTE "${src}")
			list(APPEND abs_sources "${src}")
		else()
			list(APPEND abs_sources "${CMAKE_CURRENT_SOURCE_DIR}/${src}")
		endif()
	endforeach()

	add_library(${target} MODULE ${abs_sources})
	set_target_properties(${target} PROPERTIES
		PREFIX ""
		SUFFIX ""
		OUTPUT_NAME "${output_name}"
		LIBRARY_OUTPUT_DIRECTORY "${KANSO_TRANSLATORS_DIR}"
		NO_SONAME ON)
	target_link_options(${target} PRIVATE "-Wl,-z,defs")
	kanso_configure_kit(${target})
	kanso_catalog_stub(${target})

	set(own_dirs)
	foreach(src IN LISTS abs_sources)
		get_filename_component(dir "${src}" DIRECTORY)
		list(APPEND own_dirs "${dir}")
	endforeach()
	list(REMOVE_DUPLICATES own_dirs)
	target_include_directories(${target} PRIVATE
		${KANSO_SOURCE_DIR}/libs/include/flat
		${CMAKE_CURRENT_SOURCE_DIR}/shared
		${own_dirs}
		${ARG_INCLUDES}
		${pkg_includes})

	target_link_libraries(${target} PRIVATE
		kanso_be
		kanso_translation_so
		kanso
		${pkg_libs}
		${ARG_LIBS})
	if(ARG_UTILS)
		target_link_libraries(${target} PRIVATE kanso_translators_utils)
	endif()
	if(ARG_RESOURCES)
		kanso_add_resources(${target} ${ARG_RESOURCES})
	endif()
	set_property(GLOBAL APPEND PROPERTY KANSO_TRANSLATOR_TARGETS "${target}")
endfunction()
