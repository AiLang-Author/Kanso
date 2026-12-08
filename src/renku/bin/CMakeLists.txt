# Haiku command-line tools that Renku ships in /usr/bin.
# resattr and mimeset build the MIME database at boot
# (scripts/renku-bootattrs.sh, run by AOS Init).
if(NOT RENKU_LINK_PROGRAMS)
	return()
endif()

add_executable(resattr resattr/resattr.cpp)
renku_program(resattr)
target_include_directories(resattr PRIVATE
	${RENKU_SOURCE_DIR}/libs/include/flat)
target_link_libraries(resattr PRIVATE renku_be renku)

add_executable(mimeset mimeset/mimeset.cpp)
renku_program(mimeset)
target_include_directories(mimeset PRIVATE
	${RENKU_SOURCE_DIR}/libs/include/flat
	${RENKU_SOURCE_DIR}/kits/storage)
target_link_libraries(mimeset PRIVATE renku_be renku)
renku_add_resources(mimeset mimeset/mimeset.rdef)

# Executables only. A static archive under build/src/renku would be
# whole-archived by link_probe and its undefined symbols would count.
function(renku_cli_tool name)
	cmake_parse_arguments(TOOL "" "" "LIBS;RDEFS" ${ARGN})
	file(GLOB sources CONFIGURE_DEPENDS
		"${CMAKE_CURRENT_SOURCE_DIR}/${name}/*.cpp"
		"${CMAKE_CURRENT_SOURCE_DIR}/${name}/*.c")
	if(NOT sources)
		message(FATAL_ERROR "renku_cli_tool(${name}): no sources")
	endif()
	add_executable(${name} ${sources})
	set_target_properties(${name} PROPERTIES LINKER_LANGUAGE CXX)
	foreach(src IN LISTS sources)
		if(src MATCHES "\\.c$")
			set_source_files_properties("${src}" PROPERTIES LANGUAGE CXX)
		endif()
	endforeach()
	renku_program(${name})
	target_include_directories(${name} PRIVATE
		${RENKU_SOURCE_DIR}/libs/include/flat
		${RENKU_SOURCE_DIR}/libs/include/renku
		${CMAKE_CURRENT_SOURCE_DIR}/${name}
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
	target_link_libraries(${name} PRIVATE ${TOOL_LIBS} renku_be renku)
	if(TOOL_RDEFS)
		renku_add_resources(${name} ${TOOL_RDEFS})
	endif()
endfunction()

renku_cli_tool(addattr)
renku_cli_tool(catattr)
renku_cli_tool(listattr)
renku_cli_tool(rmattr)
renku_cli_tool(copyattr)
renku_cli_tool(mvattr)

renku_cli_tool(setmime RDEFS setmime/setmime.rdef)
renku_cli_tool(settype)
renku_cli_tool(setversion)
renku_cli_tool(version)
renku_cli_tool(listres)
renku_cli_tool(xres)

renku_cli_tool(query)
renku_cli_tool(lsindex)
renku_cli_tool(mkindex)
renku_cli_tool(rmindex)
renku_cli_tool(reindex)

if(RENKU_BUILD_TESTS AND NOT CMAKE_CROSSCOMPILING)
	add_test(NAME BIN_AttrRoundTrip
		COMMAND /bin/bash "${CMAKE_CURRENT_SOURCE_DIR}/tests/attr_roundtrip.sh"
			"${RENKU_BIN_DIR}")
	add_test(NAME BIN_SetType
		COMMAND /bin/bash "${CMAKE_CURRENT_SOURCE_DIR}/tests/settype_resources.sh"
			"${RENKU_BIN_DIR}")
	add_test(NAME BIN_QueryIndex
		COMMAND /bin/bash "${CMAKE_CURRENT_SOURCE_DIR}/tests/query_index.sh"
			"${RENKU_BIN_DIR}")
	set_tests_properties(BIN_AttrRoundTrip BIN_SetType BIN_QueryIndex PROPERTIES TIMEOUT 60)
endif()
