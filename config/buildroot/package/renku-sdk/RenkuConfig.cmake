# Renku SDK. find_package(Renku) works with no -D, -I, or -L on the
# cmake command line. Headers are the flat Haiku includes.

set(RENKU_INCLUDE_DIR "/usr/include/renku")

if(NOT TARGET Renku::be)
	add_library(Renku::be SHARED IMPORTED)
	set_target_properties(Renku::be PROPERTIES
		IMPORTED_LOCATION "/usr/lib/libbe.so"
		IMPORTED_NO_SONAME TRUE
		INTERFACE_INCLUDE_DIRECTORIES "${RENKU_INCLUDE_DIR}"
		INTERFACE_COMPILE_FEATURES "cxx_std_17"
	)
	find_package(Threads REQUIRED)
	set_property(TARGET Renku::be APPEND PROPERTY
		INTERFACE_LINK_LIBRARIES Threads::Threads)
endif()

set(Renku_FOUND TRUE)
