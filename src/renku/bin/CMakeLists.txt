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

renku_cli_tool(hey RDEFS hey/hey.rdef)
renku_cli_tool(roster)
renku_cli_tool(open LIBS renku_bnetapi)
renku_cli_tool(quit)
renku_cli_tool(waitfor LIBS renku_bnetapi)
renku_cli_tool(message)
renku_cli_tool(spybmessage)

renku_cli_tool(desklink
	RDEFS desklink/desklink.rdef desklink/SpeakerBox.rdef)
# Media kit is a static archive, not part of libbe. Link the archive
# file so its public interface kit is not pulled in beside libbe.
if(TARGET renku_media)
	target_link_libraries(desklink PRIVATE
		$<TARGET_FILE:renku_media>
		renku_media_plugin)
	add_dependencies(desklink renku_media renku_media_plugin)
endif()
renku_cli_tool(alert)
renku_cli_tool(notify LIBS renku_translation_so RDEFS notify/notify.rdef)
renku_cli_tool(clipboard)
renku_cli_tool(filepanel LIBS renku_tracker_so)
# Bayesian spam server. The inbound spam_filter add-on scripts this
# program; it is not linked into the add-on. Link the mail archive by
# path so its static kit edges are not pulled in beside libbe.
renku_cli_tool(spamdbm
	LIBS $<TARGET_FILE:renku_mail> renku_tracker_so renku_translation_so
	RDEFS spamdbm/spamdbm.rdef)
add_dependencies(spamdbm renku_mail)
renku_cli_tool(trash)
renku_cli_tool(draggers)
renku_cli_tool(setdecor)
renku_cli_tool(setcontrollook)
renku_cli_tool(screeninfo)
renku_cli_tool(listfont)
renku_cli_tool(modifiers)
renku_cli_tool(translate LIBS renku_translation_so)
renku_cli_tool(urlwrapper RDEFS urlwrapper/urlwrapper.rdef)
renku_cli_tool(finddir)
renku_cli_tool(findpaths)
renku_cli_tool(isvolume)

renku_cli_tool(shutdown)
renku_cli_tool(sysinfo)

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
	add_test(NAME BIN_Desktop
		COMMAND /bin/bash "${CMAKE_CURRENT_SOURCE_DIR}/tests/desktop.sh"
			"${RENKU_BIN_DIR}")
	add_test(NAME BIN_System
		COMMAND /bin/bash "${CMAKE_CURRENT_SOURCE_DIR}/tests/system.sh"
			"${RENKU_BIN_DIR}")
	set_tests_properties(BIN_AttrRoundTrip BIN_SetType BIN_QueryIndex
		BIN_Desktop BIN_System PROPERTIES TIMEOUT 60)
endif()

if(RENKU_BUILD_TESTS AND NOT CMAKE_CROSSCOMPILING
		AND TARGET GTest::gtest_main AND TARGET renku_registrar_bin
		AND TARGET renku-rc)
	find_package(Threads REQUIRED)

	add_executable(bin_script_app tests/BinScriptApp.cpp)
	target_compile_definitions(bin_script_app PRIVATE
		APP_SIGNATURE="application/x-vnd.renku-bin-script")
	target_include_directories(bin_script_app PRIVATE
		${RENKU_SOURCE_DIR}/libs/include/flat
		${RENKU_SOURCE_DIR}/kits/app
		${RENKU_SOURCE_DIR}/kits/support
		${RENKU_SOURCE_DIR}/kits/storage)
	target_link_libraries(bin_script_app PRIVATE renku_be renku)
	renku_program(bin_script_app)
	renku_add_resources(bin_script_app tests/bin_script_app.rdef)

	add_executable(bin_script_tests tests/BinScriptTest.cpp)
	add_dependencies(bin_script_tests
		renku_registrar_bin bin_script_app hey roster open quit message settype)
	target_compile_features(bin_script_tests PRIVATE cxx_std_17)
	target_compile_options(bin_script_tests PRIVATE -Wno-multichar)
	target_compile_definitions(bin_script_tests PRIVATE
		BIN_DIR="${RENKU_BIN_DIR}"
		BIN_SCRIPT_APP="$<TARGET_FILE:bin_script_app>"
		ROSTER_REGISTRAR="$<TARGET_FILE:renku_registrar_bin>")
	target_include_directories(bin_script_tests PRIVATE
		${RENKU_SOURCE_DIR}/libs/include/flat
		${RENKU_SOURCE_DIR}/kits/app
		${RENKU_SOURCE_DIR}/kits/support
		${RENKU_SOURCE_DIR}/kits/storage)
	target_link_libraries(bin_script_tests PRIVATE
		renku_be renku GTest::gtest_main Threads::Threads)
	include(GoogleTest)
	gtest_discover_tests(bin_script_tests
		DISCOVERY_MODE PRE_TEST
		PROPERTIES RESOURCE_LOCK roster_registrar TIMEOUT 120)
endif()
