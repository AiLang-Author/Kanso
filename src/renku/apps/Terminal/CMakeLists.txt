file(GLOB TERMINAL_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp")
list(REMOVE_ITEM TERMINAL_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/TermMain.cpp")

add_library(renku_terminal STATIC
	${TERMINAL_SOURCES}
	VTKeyTbl.c
	VTPrsTbl.c
)
target_include_directories(renku_terminal PRIVATE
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
	${RENKU_SOURCE_DIR}/libs/librenku
)
renku_configure_kit(renku_terminal)
target_compile_options(renku_terminal PRIVATE
	-ffunction-sections
	-fdata-sections
)
target_link_libraries(renku_terminal PUBLIC
	renku_interface
	renku_textencoding
	renku_translation
	renku_shared
)

if(RENKU_LINK_PROGRAMS)
	add_executable(Terminal TermMain.cpp)
	target_link_libraries(Terminal PRIVATE renku_terminal renku)
endif()
