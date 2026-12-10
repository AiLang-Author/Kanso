# Kanso's bundled Anti-Grain Geometry. Static lib, not part of libkanso.
# Sources stay in the haiku-upstream submodule (read-only).

set(AGG_SRC ${HAIKU_SOURCE_DIR}/src/libs/agg/src)
file(GLOB AGG_SOURCES CONFIGURE_DEPENDS ${AGG_SRC}/*.cpp)

add_library(kanso_agg STATIC ${AGG_SOURCES})
target_include_directories(kanso_agg PRIVATE
	${HAIKU_SOURCE_DIR}/headers/libs/agg
)
kanso_configure_kit(kanso_agg)
# Third-party renderer; Kanso builds it with warnings off.
target_compile_options(kanso_agg PRIVATE -w)
