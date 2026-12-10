# renku_port_program(<target> [OUTPUT_NAME name] [LIBS ...] [RDEFS ...]
#                    [DEFINES ...] [EXCLUDE name...])
#
# Build a Haiku application or preference as three artifacts:
#   renku_port_<target>   static archive for the link probe (main renamed)
#   <target>              shared module <Name>.so, the code load_add_on maps
#   renku_bin_<target>    thin executable /usr/bin/<Name> that calls that main
# The executable keeps the .haiku.rsrc resources. The module is what glibc
# can dlopen; a PIE executable cannot. renku_finish_ported_apps() links both
# after renku_be exists. Called from the directory that owns the sources.

function(renku_port_program target)
	cmake_parse_arguments(APP "" "OUTPUT_NAME" "LIBS;RDEFS;DEFINES;EXCLUDE" ${ARGN})

	file(GLOB_RECURSE sources CONFIGURE_DEPENDS
		"${CMAKE_CURRENT_SOURCE_DIR}/*.cpp"
		"${CMAKE_CURRENT_SOURCE_DIR}/*.c")
	# A tests/ directory of this app, not a parent directory that happens
	# to be named tests. The replicant probe lives under image/tests/.
	set(kept)
	foreach(src IN LISTS sources)
		file(RELATIVE_PATH rel "${CMAKE_CURRENT_SOURCE_DIR}" "${src}")
		if(rel MATCHES "(^|/)tests/")
			continue()
		endif()
		list(APPEND kept "${src}")
	endforeach()
	set(sources "${kept}")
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

	if(APP_OUTPUT_NAME)
		set(oname "${APP_OUTPUT_NAME}")
	else()
		set(oname "${target}")
	endif()

	# The public target name stays <App>, so later CMakeLists that add
	# sources or libraries to the program attach them to the module.
	add_library(${target} SHARED ${sources})
	target_include_directories(${target} PRIVATE ${includes})
	if(APP_DEFINES)
		target_compile_definitions(${target} PRIVATE ${APP_DEFINES})
	endif()
	renku_configure_kit(${target})
	set_target_properties(${target} PROPERTIES
		PREFIX ""
		OUTPUT_NAME "${oname}"
		SUFFIX ".so"
		LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib/renku/apps")
	set_property(TARGET ${target} PROPERTY RENKU_EXTRA_LIBS "${APP_LIBS}")
	set_property(TARGET ${target} PROPERTY RENKU_APP_OUTPUT "${oname}")
	set_property(TARGET ${target} PROPERTY RENKU_APP_EXE "renku_bin_${target}")
	set_property(GLOBAL APPEND PROPERTY RENKU_PORTED_APPS "${target}")

	# One stub for every app. The module keeps the symbol main and also
	# exports it as renku_app_main, so this C file can call it without
	# knowing the C++ signature. x86-64 ignores the unused argc/argv when
	# the app's main takes none.
	set(stub "${CMAKE_BINARY_DIR}/renku_app_main_stub.c")
	if(NOT EXISTS "${stub}")
		file(WRITE "${stub}"
"extern int renku_app_main(int argc, char **argv);
int main(int argc, char **argv)
{
	return renku_app_main(argc, argv);
}
")
	endif()

	add_executable("renku_bin_${target}" "${stub}")

	if(NOT APP_RDEFS)
		file(GLOB APP_RDEFS CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.rdef")
	endif()
	if(APP_RDEFS)
		renku_add_resources("renku_bin_${target}" ${APP_RDEFS})
	endif()
endfunction()

# An input_server add-on. The server dlopens a module whose path contains
# input_server/<kind> and calls instantiate_input_*. KIND is one or more of
# devices, filters, and methods. The same module is copied into each kind:
# the directory is how the server tells a device from a filter. The static
# archive is the syntax check. The module is what the image stages.
function(renku_port_addon target)
	cmake_parse_arguments(ADDON "" "OUTPUT_NAME" "KIND;SOURCES;INCLUDES" ${ARGN})
	if(NOT ADDON_SOURCES)
		message(FATAL_ERROR "renku_port_addon(${target}): no sources")
	endif()
	if(NOT ADDON_KIND)
		message(FATAL_ERROR "renku_port_addon(${target}): KIND is required")
	endif()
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
		${ADDON_INCLUDES})
	set(archive "renku_port_${target}")
	add_library(${archive} STATIC ${ADDON_SOURCES})
	target_include_directories(${archive} PRIVATE ${includes})
	renku_configure_kit(${archive})
	list(GET ADDON_KIND 0 primary)
	set_target_properties(${archive} PROPERTIES RENKU_INPUT_KIND "${primary}")
	if(NOT RENKU_LINK_PROGRAMS)
		return()
	endif()

	if(ADDON_OUTPUT_NAME)
		set(oname "${ADDON_OUTPUT_NAME}")
	else()
		set(oname "${target}")
	endif()
	set(dir "${CMAKE_BINARY_DIR}/renku-addons/input_server/${primary}")
	file(MAKE_DIRECTORY "${dir}")
	add_library(${target} MODULE ${ADDON_SOURCES})
	target_include_directories(${target} PRIVATE ${includes})
	renku_configure_kit(${target})
	set_target_properties(${target} PROPERTIES
		PREFIX ""
		SUFFIX ""
		OUTPUT_NAME "${oname}"
		LIBRARY_OUTPUT_DIRECTORY "${dir}"
		NO_SONAME ON)
	set_property(TARGET ${target} PROPERTY RENKU_INPUT_KINDS "${ADDON_KIND}")
	set_property(GLOBAL APPEND PROPERTY RENKU_PORTED_ADDONS "${target}")
	# Extra kinds are copies. add_custom_command has to be issued in the
	# directory that created the target.
	list(POP_FRONT ADDON_KIND)
	foreach(kind IN LISTS ADDON_KIND)
		set(dest "${CMAKE_BINARY_DIR}/renku-addons/input_server/${kind}/${oname}")
		add_custom_command(TARGET ${target} POST_BUILD
			COMMAND ${CMAKE_COMMAND} -E make_directory
				"${CMAKE_BINARY_DIR}/renku-addons/input_server/${kind}"
			COMMAND ${CMAKE_COMMAND} -E copy "$<TARGET_FILE:${target}>" "${dest}")
	endforeach()
endfunction()

# Link the add-on modules after renku_be exists. Called from KansoShared.
function(renku_finish_ported_addons)
	if(NOT RENKU_LINK_PROGRAMS)
		return()
	endif()
	get_property(addons GLOBAL PROPERTY RENKU_PORTED_ADDONS)
	if(NOT addons)
		return()
	endif()
	foreach(addon IN LISTS addons)
		target_link_libraries(${addon} PRIVATE renku_be renku)
		# BInputServerFilter, BInputServerDevice, and BInputServerMethod
		# are compiled into input_server. That binary is linked
		# --export-dynamic, and load_add_on uses RTLD_NOW, so these
		# references resolve when the server opens the module. -z defs
		# would reject them at link time.
		renku_catalog_stub(${addon})
	endforeach()
endfunction()

function(renku_finish_ported_apps)
	get_property(apps GLOBAL PROPERTY RENKU_PORTED_APPS)
	if(NOT apps)
		return()
	endif()
	# objcopy --redefine-sym updates .symtab and leaves .dynsym as main,
	# so the thin executable never sees the new name. Alias it at link
	# time and keep main out of the dynamic table. An exact name beats
	# the wildcard, so instantiate_* stays exported.
	set(ver "${CMAKE_BINARY_DIR}/renku_app_module.ver")
	if(NOT EXISTS "${ver}")
		file(WRITE "${ver}"
"{
  global:
    *;
  local:
    main;
};
")
	endif()
	foreach(app IN LISTS apps)
		get_target_property(extra ${app} RENKU_EXTRA_LIBS)
		if(extra STREQUAL "extra-NOTFOUND")
			set(extra "")
		endif()
		get_target_property(oname ${app} RENKU_APP_OUTPUT)
		get_target_property(exe ${app} RENKU_APP_EXE)

		target_link_libraries(${app} PRIVATE ${extra} renku_be renku)
		# -Bsymbolic-functions: a function this module defines binds to
		# itself, so Deskbar's Switcher does not satisfy the Switcher app.
		# Data symbols (typeinfo) stay interposable so dynamic_cast of a
		# replicant view still sees libbe's BView.
		target_link_options(${app} PRIVATE
			"-Wl,-z,defs"
			"-Wl,-Bsymbolic-functions"
			"-Wl,--defsym=renku_app_main=main"
			"-Wl,--version-script=${ver}")
		set_property(TARGET ${app} APPEND PROPERTY BUILD_RPATH
			"${RENKU_LIB_DIR}")
		set_property(TARGET ${app} APPEND PROPERTY BUILD_RPATH
			"\$ORIGIN/../..")
		# GetCatalog() is a hidden per-image symbol. The code now lives
		# in the module, so the stub does too.
		renku_catalog_stub(${app})

		set(final "${CMAKE_BINARY_DIR}/lib/renku/apps/${oname}.so")

		set_target_properties(${exe} PROPERTIES
			RUNTIME_OUTPUT_DIRECTORY "${RENKU_BIN_DIR}"
			OUTPUT_NAME "${oname}")
		add_dependencies(${exe} ${app})
		# -lName looks for libName.so. The module file is Name.so, so pass
		# that path straight to the linker. CMake would otherwise rewrite a
		# bare path into -lName.
		target_link_libraries(${exe} PRIVATE
			"-Wl,--no-as-needed" "-Wl,${final}" "-Wl,--as-needed")
		set_property(TARGET ${exe} APPEND PROPERTY LINK_DEPENDS "${final}")
		target_link_options(${exe} PRIVATE
			"-Wl,-z,defs"
			# -z defs walks into the module. ld does not search the
			# module's RUNPATH while linking the executable, so point
			# it at the kit libraries the module was linked against.
			"-Wl,-rpath-link,${RENKU_LIB_DIR}"
			"-Wl,-rpath-link,${CMAKE_BINARY_DIR}/src/renku/libs/librenku")
		# /usr/bin/<Name> and build/renku-bin/<Name> both find the module
		# at ../lib/renku/apps/<Name>.so. The absolute entry is the build
		# tree; the guest skips it when that directory is absent.
		set_property(TARGET ${exe} PROPERTY BUILD_RPATH
			"${CMAKE_BINARY_DIR}/lib/renku/apps;\$ORIGIN/../lib/renku/apps")
	endforeach()
endfunction()
