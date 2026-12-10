# C sources are libvterm. -std=c++17 applies only to the window code.
set(LIBVTERM_SOURCES
	libvterm/src/encoding.c
	libvterm/src/keyboard.c
	libvterm/src/mouse.c
	libvterm/src/parser.c
	libvterm/src/pen.c
	libvterm/src/screen.c
	libvterm/src/state.c
	libvterm/src/unicode.c
	libvterm/src/vterm.c
)

file(GLOB TERMINAL_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp")
list(REMOVE_ITEM TERMINAL_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/TermMain.cpp")

add_library(kanso_terminal STATIC
	${TERMINAL_SOURCES}
	${LIBVTERM_SOURCES}
)
target_include_directories(kanso_terminal PRIVATE
	${KANSO_SOURCE_DIR}/libs/include/flat
	${CMAKE_CURRENT_SOURCE_DIR}
	${CMAKE_CURRENT_SOURCE_DIR}/libvterm/include
	${CMAKE_CURRENT_SOURCE_DIR}/libvterm/src
	${KANSO_SOURCE_DIR}/kits/support
	${KANSO_SOURCE_DIR}/kits/app
	${KANSO_SOURCE_DIR}/kits/interface
	${KANSO_SOURCE_DIR}/kits/storage
	${KANSO_SOURCE_DIR}/libs/libkanso
)
set_target_properties(kanso_terminal PROPERTIES
	CXX_STANDARD 17
	CXX_STANDARD_REQUIRED ON
	C_STANDARD 11
	C_STANDARD_REQUIRED ON
	POSITION_INDEPENDENT_CODE ON
)
target_compile_options(kanso_terminal PRIVATE
	-fPIC
	$<$<COMPILE_LANGUAGE:CXX>:-std=c++17>
	$<$<COMPILE_LANGUAGE:CXX>:-Wno-multichar>
	$<$<COMPILE_LANGUAGE:C>:-std=c11>
)
target_link_libraries(kanso_terminal PUBLIC
	kanso_interface
)

if(KANSO_LINK_PROGRAMS)
	add_executable(Terminal TermMain.cpp)
	target_link_libraries(Terminal PRIVATE kanso_terminal)
	kanso_add_resources(Terminal Terminal.rdef)
endif()
