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

# Kits, servers, and apps compile as objects but do not link yet.
# The hw bring-up layer builds with this option left OFF.
option(RENKU_BUILD_KITS "Build Haiku kits, servers, and apps" OFF)
if(RENKU_BUILD_KITS)
    # --- Support Kit (no dependencies) ---
    add_subdirectory(src/renku/kits/support)

    # --- Storage Kit (depends on support) ---
    add_subdirectory(src/renku/kits/storage)

    # --- App Kit (depends on support; IPC-001 is critical path) ---
    add_subdirectory(src/renku/kits/app)

    # --- Interface Kit (depends on app, support) ---
    add_subdirectory(src/renku/kits/interface)

    # --- Media Kit ---
    add_subdirectory(src/renku/kits/media)

    # --- Network Kit ---
    add_subdirectory(src/renku/kits/network)

    # --- Translation Kit ---
    add_subdirectory(src/renku/kits/translation)

    # --- Locale Kit ---
    add_subdirectory(src/renku/kits/locale)

    # --- Servers ---
    add_subdirectory(src/renku/servers/app_server)
    add_subdirectory(src/renku/servers/registrar)
    add_subdirectory(src/renku/servers/input_server)

    # --- Apps ---
    add_subdirectory(src/renku/apps/Tracker)
    add_subdirectory(src/renku/apps/Deskbar)
    add_subdirectory(src/renku/apps/Terminal)
endif()

# enable_testing() has to run before any add_test / gtest_discover_tests.
option(RENKU_BUILD_TESTS "Build test suites" ON)
if(RENKU_BUILD_TESTS)
    enable_testing()
endif()

# Display and input. Links and runs without the kits.
add_subdirectory(src/renku/libs/hw)
add_subdirectory(src/renku/tools)

if(RENKU_BUILD_TESTS)
    find_package(GTest QUIET)
    add_subdirectory(src/renku/libs/tests)
endif()
