# app_server (GFX-004/005/006/008/011/013). Static archive. main() is a
# separate program, built only with RENKU_LINK_PROGRAMS.
find_package(PkgConfig REQUIRED)
pkg_check_modules(FREETYPE2 REQUIRED freetype2)

file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp")
# CursorData.cpp is #included by CursorManager.cpp. Compiling it again
# duplicates kCursorFallbackBits.
list(FILTER SOURCES EXCLUDE REGEX "/tests/|/main\\.cpp$|/app_server_fbsmoke\\.cpp$|/CursorData\\.cpp$")

set(LINPROG ${HAIKU_SOURCE_DIR}/src/libs/linprog)
list(APPEND SOURCES
	${LINPROG}/ActiveSetSolver.cpp
	${LINPROG}/Constraint.cpp
	${LINPROG}/LayoutOptimizer.cpp
	${LINPROG}/LinearSpec.cpp
	${LINPROG}/Summand.cpp
	${LINPROG}/Variable.cpp
)
set_property(SOURCE
	${LINPROG}/ActiveSetSolver.cpp
	${LINPROG}/LayoutOptimizer.cpp
	APPEND PROPERTY COMPILE_OPTIONS
		"-include" "${CMAKE_CURRENT_SOURCE_DIR}/linprog_rename.h"
)

add_library(renku_app_server STATIC ${SOURCES})
# Server sources ship Window.h, View.h, Screen.h, and Bitmap.h that are not
# the kit headers. -iquote finds those for "quotes" only. Angle-bracket
# includes keep resolving to flat/ and the Haiku private headers.
set(SERVER_QUOTE_DIRS
	${CMAKE_CURRENT_SOURCE_DIR}
	${CMAKE_CURRENT_SOURCE_DIR}/decorator
	${CMAKE_CURRENT_SOURCE_DIR}/drawing
	${CMAKE_CURRENT_SOURCE_DIR}/drawing/Painter
	${CMAKE_CURRENT_SOURCE_DIR}/drawing/Painter/drawing_modes
	${CMAKE_CURRENT_SOURCE_DIR}/drawing/Painter/bitmap_painter
	${CMAKE_CURRENT_SOURCE_DIR}/font
	${CMAKE_CURRENT_SOURCE_DIR}/stackandtile
)
foreach(dir ${SERVER_QUOTE_DIRS})
	target_compile_options(renku_app_server PUBLIC "SHELL:-iquote ${dir}")
endforeach()
target_include_directories(renku_app_server PUBLIC
	${RENKU_SOURCE_DIR}/libs/include/flat
	${FREETYPE2_INCLUDE_DIRS}
	${HAIKU_SOURCE_DIR}/headers/libs/agg
	${HAIKU_SOURCE_DIR}/headers/libs/linprog
	${HAIKU_SOURCE_DIR}/src/libs/linprog
	${HAIKU_SOURCE_DIR}/headers/os/game
	${HAIKU_SOURCE_DIR}/headers/private/graphics
	${HAIKU_SOURCE_DIR}/headers/private/input
)
renku_configure_kit(renku_app_server)
target_link_libraries(renku_app_server PUBLIC
	renku_interface
	renku_agg
	renku_hw
	${FREETYPE2_LIBRARIES}
)

option(RENKU_LINK_PROGRAMS "Link app_server and app_server_fbsmoke" OFF)
