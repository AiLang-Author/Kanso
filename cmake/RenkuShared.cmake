# Shared kits an application links, in the sonames Haiku uses.
# Static archives stay for the tests. Grouping follows the upstream Jamfiles:
#   libbe.so          app, interface, locale, storage, support, plus the
#                     static libshared, libicon, and libagg that Haiku folds in
#   libbnetapi.so     network kit (src/kits/network/libnetapi)
#   libtracker.so     tracker kit
#   libtranslation.so translation kit, with libtextencoding's objects inside
#                     (upstream links that as its own shared library; nothing
#                     here dlopens libtextencoding.so)
# Programs link these with -z defs. A missing symbol is a real link failure.

set(RENKU_SYMBOL_VERSIONS "${CMAKE_BINARY_DIR}/renku-symbol-versions.ver")
execute_process(
	COMMAND "${CMAKE_SOURCE_DIR}/scripts/symbol_versions.sh"
		"${CMAKE_SOURCE_DIR}/src/renku"
	OUTPUT_FILE "${RENKU_SYMBOL_VERSIONS}"
	COMMAND_ERROR_IS_FATAL ANY)

set(RENKU_LIB_DIR "${CMAKE_BINARY_DIR}/renku-lib")
set(RENKU_BIN_DIR "${CMAKE_BINARY_DIR}/renku-bin")

find_package(PkgConfig REQUIRED)
pkg_check_modules(RENKU_ICU REQUIRED icu-uc icu-i18n)
pkg_check_modules(RENKU_SSL REQUIRED openssl)
pkg_check_modules(RENKU_FT REQUIRED freetype2)
pkg_check_modules(RENKU_DRM REQUIRED libdrm)
pkg_check_modules(RENKU_BLKID REQUIRED blkid)
find_package(Threads REQUIRED)

function(renku_shared_library target soname)
	add_library(${target} SHARED "${CMAKE_SOURCE_DIR}/cmake/renku_shared_anchor.cpp")
	set_target_properties(${target} PROPERTIES
		OUTPUT_NAME "${soname}"
		LIBRARY_OUTPUT_DIRECTORY "${RENKU_LIB_DIR}")
	target_link_options(${target} PRIVATE
		"-Wl,-z,defs"
		"-Wl,--version-script=${RENKU_SYMBOL_VERSIONS}")
endfunction()

# Whole-archive via the archive path, not the target, so PUBLIC kit edges
# are not linked a second time.
function(renku_whole_archive target)
	set(files "")
	foreach(arc ${ARGN})
		add_dependencies(${target} ${arc})
		# The archive is named on the link line, not as a CMake library, so
		# Ninja would not relink when its contents change.
		set_property(TARGET ${target} APPEND PROPERTY
			LINK_DEPENDS "$<TARGET_FILE:${arc}>")
		list(APPEND files "$<TARGET_FILE:${arc}>")
	endforeach()
	list(JOIN files " " joined)
	target_link_options(${target} PRIVATE
		"SHELL:-Wl,--whole-archive ${joined} -Wl,--no-whole-archive")
endfunction()

# GetCatalog() is a hidden per-image symbol (liblocalestub.a upstream).
# libbe already has it via the locale kit. Every other shared library
# whose objects call it needs its own copy.
function(renku_catalog_stub target)
	target_sources(${target} PRIVATE
		"${RENKU_SOURCE_DIR}/kits/locale/CatalogStub.cpp")
	renku_adopt_build(${target} renku_locale)
endfunction()

function(renku_adopt_build exe lib)
	target_include_directories(${exe} PRIVATE
		"$<TARGET_PROPERTY:${lib},INCLUDE_DIRECTORIES>")
	target_compile_definitions(${exe} PRIVATE
		"$<TARGET_PROPERTY:${lib},COMPILE_DEFINITIONS>")
	target_compile_options(${exe} PRIVATE
		"$<TARGET_PROPERTY:${lib},COMPILE_OPTIONS>")
endfunction()

renku_shared_library(renku_be be)
# libshared.a is static upstream and is folded into the libraries that call
# it. Three objects reach outside libbe: IconButton and BitmapButton call
# BTranslationUtils::GetBitmap, and QueryFile calls MatchArchivedVolume.
# Those go with translation and tracker. The rest only need libbe.
renku_whole_archive(renku_be
	renku_support renku_storage renku_app renku_interface
	renku_locale renku_icon renku_agg)
set(_shared_obj_dir
	"${CMAKE_BINARY_DIR}/src/renku/kits/shared/CMakeFiles/renku_shared.dir")
set(_be_shared "${RENKU_LIB_DIR}/librenku_shared_be.a")
add_custom_command(
	OUTPUT "${_be_shared}"
	COMMAND ${CMAKE_COMMAND} -E make_directory "${RENKU_LIB_DIR}"
	COMMAND ${CMAKE_COMMAND} -E copy
		"${CMAKE_BINARY_DIR}/src/renku/kits/shared/librenku_shared.a"
		"${_be_shared}"
	COMMAND ${CMAKE_AR} d "${_be_shared}"
		IconButton.cpp.o BitmapButton.cpp.o QueryFile.cpp.o
	DEPENDS renku_shared
	VERBATIM)
add_custom_target(renku_shared_for_be DEPENDS "${_be_shared}")
add_dependencies(renku_be renku_shared_for_be)
set_property(TARGET renku_be APPEND PROPERTY LINK_DEPENDS "${_be_shared}")
target_link_options(renku_be PRIVATE
	"SHELL:-Wl,--whole-archive ${_be_shared} -Wl,--no-whole-archive")
target_link_libraries(renku_be PRIVATE renku ${RENKU_ICU_LIBRARIES} z zstd m)
renku_add_resources(renku_be
	"${RENKU_SOURCE_DIR}/kits/libbe/libbe_version.rdef"
	"${RENKU_SOURCE_DIR}/kits/libbe/CountryFlags.rdef"
	"${RENKU_SOURCE_DIR}/kits/libbe/Icons.rdef"
	"${RENKU_SOURCE_DIR}/kits/libbe/LanguageFlags.rdef")

renku_shared_library(renku_translation_so translation)
renku_whole_archive(renku_translation_so renku_translation renku_textencoding)
renku_catalog_stub(renku_translation_so)
add_dependencies(renku_translation_so renku_shared)
target_link_libraries(renku_translation_so PRIVATE
	renku_be renku ${RENKU_ICU_LIBRARIES}
	"${_shared_obj_dir}/IconButton.cpp.o"
	"${_shared_obj_dir}/BitmapButton.cpp.o")

renku_shared_library(renku_bnetapi bnetapi)
renku_whole_archive(renku_bnetapi renku_network)
target_link_libraries(renku_bnetapi PRIVATE
	renku_be renku ${RENKU_SSL_LIBRARIES} ${RENKU_ICU_LIBRARIES})

renku_shared_library(renku_tracker_so tracker)
renku_whole_archive(renku_tracker_so renku_tracker)
renku_catalog_stub(renku_tracker_so)
add_dependencies(renku_tracker_so renku_shared)
target_link_libraries(renku_tracker_so PRIVATE
	renku_be renku_translation_so renku m
	"${_shared_obj_dir}/QueryFile.cpp.o")
renku_add_resources(renku_tracker_so
	"${RENKU_SOURCE_DIR}/kits/tracker/TrackerIcons.rdef"
	"${RENKU_SOURCE_DIR}/kits/tracker/libtracker.rdef")

if(NOT RENKU_LINK_PROGRAMS)
	return()
endif()

function(renku_program target)
	set_target_properties(${target} PROPERTIES
		RUNTIME_OUTPUT_DIRECTORY "${RENKU_BIN_DIR}")
	target_link_options(${target} PRIVATE "-Wl,-z,defs")
	renku_configure_kit(${target})
	# B_TRANSLATE calls the hidden per-image GetCatalog().
	renku_catalog_stub(${target})
endfunction()

add_executable(renku_app_server_bin
	"${RENKU_SOURCE_DIR}/servers/app_server/main.cpp")
set_target_properties(renku_app_server_bin PROPERTIES OUTPUT_NAME app_server)
renku_adopt_build(renku_app_server_bin renku_app_server)
renku_program(renku_app_server_bin)
renku_whole_archive(renku_app_server_bin renku_app_server renku_hw)
# Whole-archive names the .a, so renku_hw's public -ldrm does not come along.
target_link_libraries(renku_app_server_bin PRIVATE
	renku_be renku ${RENKU_FT_LIBRARIES} ${RENKU_DRM_LIBRARIES})
renku_add_resources(renku_app_server_bin
	"${RENKU_SOURCE_DIR}/servers/app_server/app_server.rdef")

add_executable(app_server_fbsmoke
	"${RENKU_SOURCE_DIR}/servers/app_server/app_server_fbsmoke.cpp")
renku_adopt_build(app_server_fbsmoke renku_app_server)
renku_program(app_server_fbsmoke)
renku_whole_archive(app_server_fbsmoke renku_app_server renku_hw)
target_link_libraries(app_server_fbsmoke PRIVATE
	renku_be renku ${RENKU_FT_LIBRARIES} ${RENKU_DRM_LIBRARIES})

renku_program(renku_registrar_bin)
renku_adopt_build(renku_registrar_bin renku_registrar)
renku_whole_archive(renku_registrar_bin renku_registrar)
target_link_libraries(renku_registrar_bin PRIVATE renku_be renku)

renku_program(renku_input_server_bin)
renku_adopt_build(renku_input_server_bin renku_input_server)
renku_whole_archive(renku_input_server_bin renku_input_server renku_hw)
target_link_libraries(renku_input_server_bin PRIVATE
	renku_be renku ${RENKU_DRM_LIBRARIES})
# Add-ons subclass the classes in this binary. dlopen resolves them
# only if the executable exports its dynamic symbols.
target_link_options(renku_input_server_bin PRIVATE "-Wl,--export-dynamic")

renku_program(net_server)
renku_adopt_build(net_server renku_net_server)
renku_whole_archive(net_server renku_net_server)
target_link_libraries(net_server PRIVATE renku_bnetapi renku_be renku)

renku_program(mount_server)
renku_adopt_build(mount_server renku_mount)
renku_whole_archive(mount_server renku_mount)
target_link_libraries(mount_server PRIVATE
	renku_be renku ${RENKU_BLKID_LIBRARIES} Threads::Threads)

if(TARGET media_server)
	renku_program(media_server)
	renku_adopt_build(media_server renku_media_server)
	renku_whole_archive(media_server renku_media_server)
	target_link_libraries(media_server PRIVATE
		renku_media renku_be renku Threads::Threads)
endif()

# ALSA and PipeWire stay in these executables. A static archive that
# referenced them would fail the link probe.
find_package(PkgConfig QUIET)
if(PkgConfig_FOUND)
	pkg_check_modules(RENKU_AUDIO_ALSA alsa)
	pkg_check_modules(RENKU_AUDIO_PW libpipewire-0.3)
endif()
if(TARGET media_presenter)
	renku_program(media_presenter)
	target_include_directories(media_presenter PRIVATE
		${RENKU_AUDIO_ALSA_INCLUDE_DIRS})
	target_link_directories(media_presenter PRIVATE
		${RENKU_AUDIO_ALSA_LIBRARY_DIRS})
	target_link_libraries(media_presenter PRIVATE
		renku_media renku_be renku ${RENKU_AUDIO_ALSA_LIBRARIES}
		m Threads::Threads)
	if(RENKU_AUDIO_PW_FOUND)
		target_compile_definitions(media_presenter PRIVATE RENKU_HAVE_PIPEWIRE)
		target_include_directories(media_presenter PRIVATE
			${RENKU_AUDIO_PW_INCLUDE_DIRS})
		target_link_directories(media_presenter PRIVATE
			${RENKU_AUDIO_PW_LIBRARY_DIRS})
		target_link_libraries(media_presenter PRIVATE
			${RENKU_AUDIO_PW_LIBRARIES})
	endif()
endif()
if(TARGET media_check AND RENKU_AUDIO_ALSA_FOUND)
	renku_program(media_check)
	target_include_directories(media_check PRIVATE
		${RENKU_AUDIO_ALSA_INCLUDE_DIRS})
	target_link_directories(media_check PRIVATE
		${RENKU_AUDIO_ALSA_LIBRARY_DIRS})
	target_link_libraries(media_check PRIVATE
		renku_media renku_be renku ${RENKU_AUDIO_ALSA_LIBRARIES}
		m Threads::Threads)
endif()
if(TARGET renku-audio-policy AND RENKU_AUDIO_ALSA_FOUND)
	set_target_properties(renku-audio-policy PROPERTIES
		RUNTIME_OUTPUT_DIRECTORY "${RENKU_BIN_DIR}")
	target_include_directories(renku-audio-policy PRIVATE
		${RENKU_AUDIO_ALSA_INCLUDE_DIRS})
	target_link_directories(renku-audio-policy PRIVATE
		${RENKU_AUDIO_ALSA_LIBRARY_DIRS})
	target_link_options(renku-audio-policy PRIVATE "-Wl,-z,defs")
	target_compile_options(renku-audio-policy PRIVATE -Wall -Wextra)
	target_link_libraries(renku-audio-policy PRIVATE
		${RENKU_AUDIO_ALSA_LIBRARIES})
endif()

if(TARGET mail_daemon)
	# The module, not the thin executable, owns the mail archives.
	# renku_finish_ported_apps() links the kits and the stub exe.
	renku_whole_archive(mail_daemon renku_mail_daemon renku_mail)
endif()

renku_program(Tracker)
target_link_libraries(Tracker PRIVATE renku_tracker_so renku_be renku)

renku_program(Deskbar)
target_link_libraries(Deskbar PRIVATE
	renku_tracker_so renku_be renku_translation_so renku)

renku_program(Terminal)
renku_adopt_build(Terminal renku_terminal)
renku_whole_archive(Terminal renku_terminal)
# BFilePanel lives in libtracker, same as upstream.
target_link_libraries(Terminal PRIVATE
	renku_be renku_translation_so renku_tracker_so renku)

renku_finish_ported_apps()
renku_finish_ported_addons()

# Host checks for the app-module rule. The probe executable is a ported
# app; these binaries are not installed.
if(RENKU_BUILD_TESTS AND TARGET GTest::gtest_main AND TARGET renku_bin_repl_probe)
	add_executable(repl_pie_bare
		"${RENKU_SOURCE_DIR}/libs/librenku/image/tests/repl/repl_pie_bare.c")
	set_target_properties(repl_pie_bare PROPERTIES POSITION_INDEPENDENT_CODE ON)

	add_library(repl_item_addon MODULE
		"${RENKU_SOURCE_DIR}/libs/librenku/image/tests/repl/repl_item_addon.c")
	set_target_properties(repl_item_addon PROPERTIES
		PREFIX ""
		OUTPUT_NAME repl_item_addon)

	add_executable(repl_kit_tests
		"${RENKU_SOURCE_DIR}/libs/librenku/image/tests/repl/ReplKitTest.cpp")
	target_include_directories(repl_kit_tests PRIVATE
		${CMAKE_BINARY_DIR}
		${RENKU_SOURCE_DIR}/libs/include/flat
		${RENKU_SOURCE_DIR}/kits/support
		${RENKU_SOURCE_DIR}/kits/app
		${RENKU_SOURCE_DIR}/kits/interface
		${RENKU_SOURCE_DIR}/kits/storage)
	target_compile_features(repl_kit_tests PRIVATE cxx_std_17)
	target_link_libraries(repl_kit_tests PRIVATE renku_be renku GTest::gtest_main)
	# The clash test is only meaningful if this executable exports
	# repl_clash_marker into the dynamic symbol table.
	target_link_options(repl_kit_tests PRIVATE "-rdynamic")
	add_dependencies(repl_kit_tests
		renku_bin_repl_probe repl_pie_bare repl_item_addon)
	file(GENERATE OUTPUT "${CMAKE_BINARY_DIR}/repl_paths.h" CONTENT
"#define REPL_PROBE \"$<TARGET_FILE:renku_bin_repl_probe>\"
#define REPL_BARE \"$<TARGET_FILE:repl_pie_bare>\"
#define REPL_ITEM \"$<TARGET_FILE:repl_item_addon>\"
")
	include(GoogleTest)
	gtest_discover_tests(repl_kit_tests)
endif()
