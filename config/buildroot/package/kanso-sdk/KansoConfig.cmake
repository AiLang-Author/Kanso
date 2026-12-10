# Kanso SDK. find_package(Kanso) works with no -D, -I, or -L on the
# cmake command line. Headers are the flat Kanso includes.

set(KANSO_INCLUDE_DIR "/usr/include/kanso")

if(NOT TARGET Kanso::be)
	add_library(Kanso::be SHARED IMPORTED)
	set_target_properties(Kanso::be PROPERTIES
		IMPORTED_LOCATION "/usr/lib/libbe.so"
		IMPORTED_NO_SONAME TRUE
		INTERFACE_INCLUDE_DIRECTORIES "${KANSO_INCLUDE_DIR}"
		INTERFACE_COMPILE_FEATURES "cxx_std_17"
	)
	find_package(Threads REQUIRED)
	set_property(TARGET Kanso::be APPEND PROPERTY
		INTERFACE_LINK_LIBRARIES Threads::Threads)
endif()

set(Kanso_FOUND TRUE)
