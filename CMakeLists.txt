cmake_minimum_required(VERSION 3.20)
project(RenkuOS
    VERSION 0.1.0
    LANGUAGES C CXX
    DESCRIPTION "Linux-native OS with Haiku userland UX"
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Haiku upstream source — read-only reference, not built
set(HAIKU_SOURCE_DIR ${CMAKE_SOURCE_DIR}/src/haiku-upstream)

# All Renku code lives here
set(RENKU_SOURCE_DIR ${CMAKE_SOURCE_DIR}/src/renku)

# Global include path for ported headers
include_directories(${RENKU_SOURCE_DIR}/libs/include)

# Kits are static libraries for the tests. Shared libraries and the
# server/app programs are added in cmake/RenkuShared.cmake once librenku
# and renku_hw exist. A static archive does not need stub symbols resolved.
include(${CMAKE_SOURCE_DIR}/cmake/RenkuKit.cmake)
include(${CMAKE_SOURCE_DIR}/cmake/RenkuResources.cmake)
include(${CMAKE_SOURCE_DIR}/cmake/RenkuApps.cmake)
option(RENKU_BUILD_KITS "Build Haiku kits, servers, and apps" ON)
option(RENKU_LINK_PROGRAMS "Link app and server executables" ON)
option(RENKU_BUILD_RC_ONLY "Build only renku-rc and the kits it links" OFF)
if(RENKU_BUILD_RC_ONLY)
    # Host tool. The cross build consumes the installed binary via -DRENKU_RC
    # and must not compile rc with the guest compiler.
    # rc writes resources through BResources and BMessage. Those pull
    # storage and app objects that reference the interface, icon, and
    # locale kits, so this build includes that closure and nothing past it.
    add_subdirectory(src/renku/kits/support)
    add_subdirectory(src/renku/kits/storage)
    add_subdirectory(src/renku/kits/app)
    # Before interface, so renku_shared does not ask for renku_translation.
    add_subdirectory(src/renku/kits/shared)
    add_subdirectory(src/renku/kits/interface)
    add_subdirectory(src/renku/kits/locale)
    add_subdirectory(src/renku/libs/agg)
    add_subdirectory(src/renku/libs/icon)
    add_subdirectory(src/renku/libs/librenku)
    add_subdirectory(src/renku/tools/rc)
    return()
endif()
if(RENKU_BUILD_KITS)
    # support, then storage, then app: app records a dependency on both.
    add_subdirectory(src/renku/kits/support)
    add_subdirectory(src/renku/kits/storage)
    add_subdirectory(src/renku/kits/app)

    # --- Interface Kit (depends on app) ---
    add_subdirectory(src/renku/kits/interface)

    # --- Media Kit (depends on interface) ---
    add_subdirectory(src/renku/kits/media)

    # --- Locale Kit (depends on app, ICU) ---
    add_subdirectory(src/renku/kits/locale)

    # --- Text encoding (depends on locale; translation links it) ---
    add_subdirectory(src/renku/kits/textencoding)

    # --- Translation Kit (depends on interface and textencoding) ---
    add_subdirectory(src/renku/kits/translation)

    # libshared (DragTrackingFilter and the other shared helpers).
    # _deferred/ is excluded. Interface links it once the target exists.
    add_subdirectory(src/renku/kits/shared)
    target_link_libraries(renku_interface PUBLIC renku_shared)

    # agg + icon stay static libs (libbe, not the runtime). The link probe
    # whole-archives every .a under src/renku, which is what resolves BIconUtils.
    add_subdirectory(src/renku/libs/agg)
    add_subdirectory(src/renku/libs/icon)
    add_subdirectory(src/renku/libs/mapm)
    target_link_libraries(renku_interface PUBLIC renku_icon)

    # --- Network Kit (placeholder; another task fills it) ---
    add_subdirectory(src/renku/kits/network)

    # --- Servers ---
    add_subdirectory(src/renku/servers/app_server)
    add_subdirectory(src/renku/servers/registrar)
    add_subdirectory(src/renku/servers/input_server)
    add_subdirectory(src/renku/servers/net_server)
    add_subdirectory(src/renku/servers/mount)

    # Tracker kit before the Tracker and Deskbar archives that link it.
    add_subdirectory(src/renku/kits/tracker)

    # Mail kit, then the daemon that links it. The app and preference
    # are tier-1 programs below.
    add_subdirectory(src/renku/kits/mail)
    add_subdirectory(src/renku/servers/mail)

    # --- Apps ---
    add_subdirectory(src/renku/apps/Tracker)
    add_subdirectory(src/renku/apps/Deskbar)
    add_subdirectory(src/renku/apps/Terminal)

    # G17 tier-1 apps and preference panels. Each directory calls
    # renku_port_program().
    set(RENKU_TIER1_APPS
        2dphysicsdemo 2pow 8dock a_book aboutsystem activitymonitor aesaddon animator
        app2png autoraise backup bafx bamkeys bdhcalc bebattle belife beohms beostilink
        bephonebook betex bevexed
        binaryclock bong bookmarkconverter bsnow butterfly cdplayer charactermap clipup clock colors
        commandtimer connect4 conway copynametoclipboard debugmonitor
        deeperpeople deskcalc desknotes diskprobe diskusage expander filwip
        flyingtroll foldershaper fontdemo functionplotter getconf gradients haiku2048 hdialog
        hexvexed icon-o-matic jammin joystickutilizer keycursor keymapswitcher launchbox lingua lockworkstation magnify mandelbrot
        matching-columns memochip netpulse networkstatus openoriginpackage
        overlayimage pad pairs pecorename
        people ponpokodiff powerstatus ppviewer processcontroller pulse quicklaunch
        randomizer rawaes remember rename resedit resourceedit runprogram
        screenkeyboard screenshot serialconnect serviceswatcher shredder showimage
        simplebackup slayer snapshot stylededit sudoku superprefs switcher taresizer
        text_search timetracker tipster tolmach transplus unicode_input_method universalscroller
        vcardpeople webwatch whereismymouse
        wordclock workspacenumber
        workspaces zookeeper
        devices musiccollection poorman mediaconverter mail iceweasel)
    foreach(app IN LISTS RENKU_TIER1_APPS)
        add_subdirectory(src/renku/apps/${app})
    endforeach()
    set(RENKU_TIER1_PREFS
        appearance backgrounds datatranslations deskbar filetypes input keymap
        locale network notifications screen shortcuts time tracker
        virtualmemory mail)
    foreach(pref IN LISTS RENKU_TIER1_PREFS)
        add_subdirectory(src/renku/preferences/${pref})
    endforeach()
endif()

# enable_testing() has to run before any add_test / gtest_discover_tests.
option(RENKU_BUILD_TESTS "Build test suites" ON)
if(RENKU_BUILD_TESTS)
    enable_testing()
    include(${CMAKE_SOURCE_DIR}/cmake/RenkuTesting.cmake)
endif()

# Network tests need GTest, which RenkuTesting defines above. The kit
# itself is configured earlier, before that target exists.
if(RENKU_BUILD_TESTS AND RENKU_BUILD_KITS AND TARGET renku_network AND TARGET GTest::gtest_main)
    add_subdirectory(src/renku/kits/network/tests)
endif()

# librenku: libroot replacement. Builds and links without the kits.
add_subdirectory(src/renku/libs/librenku)

if(RENKU_BUILD_TESTS AND TARGET renku AND TARGET GTest::gtest_main)
    add_subdirectory(src/renku/kits/media/tests)
endif()

# Display and input. Links and runs without the kits.
add_subdirectory(src/renku/libs/hw)
add_subdirectory(src/renku/tools)

# AOS Init fork. AILang sources, not part of librenku.
add_subdirectory(src/renku/init)

if(RENKU_BUILD_TESTS)
    add_subdirectory(src/renku/libs/tests)
    if(TARGET renku_terminal)
        add_subdirectory(src/renku/apps/Terminal/tests)
    endif()
    if(TARGET GTest::gtest_main AND TARGET renku_port_PoorMan)
        add_subdirectory(src/renku/apps/poorman/tests)
    endif()
    if(TARGET GTest::gtest_main AND TARGET renku_port_Devices)
        add_subdirectory(src/renku/apps/devices/tests)
    endif()
    if(TARGET GTest::gtest_main AND TARGET renku_port_MusicCollection)
        add_subdirectory(src/renku/apps/musiccollection/tests)
    endif()
    if(TARGET GTest::gtest_main AND TARGET renku_port_VirtualMemory)
        add_subdirectory(src/renku/preferences/virtualmemory/tests)
    endif()
    if(TARGET renku_tracker)
        add_subdirectory(src/renku/kits/tracker/tests)
    endif()
    if(RENKU_BUILD_KITS)
        add_subdirectory(src/renku/servers/srv_tests)
    endif()
endif()

# app_server's directory is added with the kits, before GTest and librenku
# exist. Tests and the optional programs link those, so they are added here.
if(RENKU_BUILD_TESTS AND RENKU_BUILD_KITS AND TARGET renku_app_server)
    add_subdirectory(src/renku/servers/app_server/tests)
endif()
if(RENKU_BUILD_KITS)
    include(${CMAKE_SOURCE_DIR}/cmake/RenkuShared.cmake)
endif()

# Native builds compile renku-rc. A cross build must be given -DRENKU_RC.
if(NOT CMAKE_CROSSCOMPILING AND NOT RENKU_RC AND TARGET renku)
    add_subdirectory(src/renku/tools/rc)
    set(RENKU_RC "$<TARGET_FILE:renku-rc>")
endif()

if(RENKU_BUILD_TESTS AND RENKU_BUILD_KITS AND NOT CMAKE_CROSSCOMPILING
        AND TARGET renku_storage AND TARGET renku-rc)
    add_subdirectory(src/renku/kits/storage/tests)
endif()

# Haiku command-line tools, and the system MIME types they install at boot.
if(RENKU_BUILD_KITS AND TARGET renku_be)
    add_subdirectory(src/renku/bin)
    if(RENKU_RC)
        add_subdirectory(src/renku/data/mime_db)
        add_subdirectory(src/renku/data/directory_attrs)
    endif()
endif()

if(RENKU_BUILD_TESTS AND RENKU_BUILD_KITS AND NOT CMAKE_CROSSCOMPILING
		AND TARGET renku_be AND TARGET renku_registrar_bin AND TARGET renku-rc)
	add_subdirectory(src/renku/servers/registrar/tests)
endif()

# Host-only. The tests probe files and a fake sysfs tree. They do not mount.
if(RENKU_BUILD_TESTS AND RENKU_BUILD_KITS AND NOT CMAKE_CROSSCOMPILING
		AND TARGET renku_be AND TARGET renku_mount)
	add_subdirectory(src/renku/servers/mount/tests)
endif()

# Translators (APP-032). Own block: the apps lane adds programs above.
if(RENKU_BUILD_KITS AND TARGET renku_be AND TARGET renku_translation_so)
	add_subdirectory(src/renku/add-ons/translators)
endif()

# Media add-ons (G27). Kits create renku_media_plugin; RenkuShared creates
# renku_be and RENKU_LIB_DIR. The plugin list skips itself when pkg-config
# has no ffmpeg.
if(RENKU_BUILD_KITS AND TARGET renku_be AND TARGET renku_media_plugin)
	add_subdirectory(src/renku/add-ons/media/plugins)
endif()

# Mail protocol and filter add-ons. They link renku_be, so this stays
# after RenkuShared.
if(RENKU_BUILD_KITS AND TARGET renku_be AND TARGET renku_mail)
	add_subdirectory(src/renku/add-ons/mail_daemon)
endif()

if(RENKU_BUILD_TESTS AND RENKU_BUILD_KITS AND NOT CMAKE_CROSSCOMPILING
		AND TARGET renku_mail AND TARGET renku_be AND TARGET GTest::gtest_main)
	add_subdirectory(src/renku/kits/mail/tests)
endif()

# Native job-cap check. The dev image is not a cross compile, and neither
# is a host build. The Buildroot package build is, so it skips this.
if(RENKU_BUILD_TESTS AND NOT CMAKE_CROSSCOMPILING)
	add_subdirectory(tests/selfhost)
endif()

renku_attach_recorded_resources()
