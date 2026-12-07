# Haiku command-line tools that Renku ships in /usr/bin.
# resattr and mimeset build the MIME database at boot
# (scripts/renku-bootattrs.sh, run by AOS Init).
if(NOT RENKU_LINK_PROGRAMS)
	return()
endif()

add_executable(resattr resattr/resattr.cpp)
renku_program(resattr)
target_include_directories(resattr PRIVATE
	${RENKU_SOURCE_DIR}/libs/include/flat)
target_link_libraries(resattr PRIVATE renku_be renku)

add_executable(mimeset mimeset/mimeset.cpp)
renku_program(mimeset)
target_include_directories(mimeset PRIVATE
	${RENKU_SOURCE_DIR}/libs/include/flat
	${RENKU_SOURCE_DIR}/kits/storage)
target_link_libraries(mimeset PRIVATE renku_be renku)
renku_add_resources(mimeset mimeset/mimeset.rdef)
