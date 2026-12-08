# renku_translator(<target> <output_name>
#   SOURCES <cpp>...
#   [UTILS]
#   [PKGS <pkg-config name>...]
#   [LIBS <extra link items>...]
#   [INCLUDES <dir>...]
#   [RESOURCES <rdef>...])
#
# Builds one Haiku translator as a MODULE with no filename suffix, linked
# -z defs. A missing pkg-config package skips that translator with a
# status message. It does not build a stub.

set(RENKU_TRANSLATORS_DIR "${CMAKE_BINARY_DIR}/renku-addons/Translators")
file(MAKE_DIRECTORY "${RENKU_TRANSLATORS_DIR}")

function(renku_translator target output_name)
	cmake_parse_arguments(PARSE_ARGV 2 ARG "UTILS" ""
		"SOURCES;PKGS;LIBS;INCLUDES;RESOURCES")
	if(NOT ARG_SOURCES)
		message(FATAL_ERROR "renku_translator ${output_name}: no sources")
	endif()

	set(pkg_includes)
	set(pkg_libs)
	set(index 0)
	foreach(pkg IN LISTS ARG_PKGS)
		pkg_check_modules(RENKU_TR_${target}_${index} QUIET "${pkg}")
		if(NOT RENKU_TR_${target}_${index}_FOUND)
			message(STATUS
				"Skipping translator ${output_name}: pkg-config did not find ${pkg}")
			return()
		endif()
		list(APPEND pkg_includes ${RENKU_TR_${target}_${index}_INCLUDE_DIRS})
		list(APPEND pkg_libs ${RENKU_TR_${target}_${index}_LIBRARIES})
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
		LIBRARY_OUTPUT_DIRECTORY "${RENKU_TRANSLATORS_DIR}"
		NO_SONAME ON)
	target_link_options(${target} PRIVATE "-Wl,-z,defs")
	renku_configure_kit(${target})
	renku_catalog_stub(${target})

	set(own_dirs)
	foreach(src IN LISTS abs_sources)
		get_filename_component(dir "${src}" DIRECTORY)
		list(APPEND own_dirs "${dir}")
	endforeach()
	list(REMOVE_DUPLICATES own_dirs)
	target_include_directories(${target} PRIVATE
		${RENKU_SOURCE_DIR}/libs/include/flat
		${CMAKE_CURRENT_SOURCE_DIR}/shared
		${own_dirs}
		${ARG_INCLUDES}
		${pkg_includes})

	target_link_libraries(${target} PRIVATE
		renku_be
		renku_translation_so
		renku
		${pkg_libs}
		${ARG_LIBS})
	if(ARG_UTILS)
		target_link_libraries(${target} PRIVATE renku_translators_utils)
	endif()
	if(ARG_RESOURCES)
		renku_add_resources(${target} ${ARG_RESOURCES})
	endif()
	set_property(GLOBAL APPEND PROPERTY RENKU_TRANSLATOR_TARGETS "${target}")
endfunction()
