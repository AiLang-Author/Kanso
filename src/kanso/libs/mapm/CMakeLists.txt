# MAPM (Mike's Arbitrary Precision Math) plus the expression parser DeskCalc
# and DiskProbe evaluate. The parser stays out of libbe: only those two apps
# link this archive. Sources stay in the haiku-upstream submodule.

set(MAPM_SRC ${HAIKU_SOURCE_DIR}/src/libs/mapm)
file(GLOB MAPM_SOURCES CONFIGURE_DEPENDS ${MAPM_SRC}/*.c)

add_library(kanso_mapm STATIC
	${MAPM_SOURCES}
	${KANSO_SOURCE_DIR}/kits/shared/_deferred/ExpressionParser.cpp
)
target_include_directories(kanso_mapm PUBLIC
	${HAIKU_SOURCE_DIR}/headers/libs/mapm
	${MAPM_SRC}
)
target_include_directories(kanso_mapm PRIVATE
	${KANSO_SOURCE_DIR}/libs/include/flat
)
kanso_configure_kit(kanso_mapm)
target_compile_options(kanso_mapm PRIVATE -w)
target_link_libraries(kanso_mapm PUBLIC m)
