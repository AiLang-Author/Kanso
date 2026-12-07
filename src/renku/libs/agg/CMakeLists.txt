# Haiku's bundled Anti-Grain Geometry. Static lib, not part of librenku.
# Sources stay in the haiku-upstream submodule (read-only).

set(AGG_SRC ${HAIKU_SOURCE_DIR}/src/libs/agg/src)
file(GLOB AGG_SOURCES CONFIGURE_DEPENDS ${AGG_SRC}/*.cpp)

add_library(renku_agg STATIC ${AGG_SOURCES})
target_include_directories(renku_agg PRIVATE
	${HAIKU_SOURCE_DIR}/headers/libs/agg
)
renku_configure_kit(renku_agg)
# Third-party renderer; Haiku builds it with warnings off.
target_compile_options(renku_agg PRIVATE -w)
