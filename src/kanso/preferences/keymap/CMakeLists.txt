kanso_port_program(Keymap
    LIBS kanso_tracker_so
)

foreach(_target kanso_port_Keymap Keymap)
	if(TARGET ${_target})
		target_include_directories(${_target} PRIVATE
			${KANSO_SOURCE_DIR}/servers/input_server/include
			${HAIKU_SOURCE_DIR}/headers/os/add-ons/input_server)
	endif()
endforeach()
unset(_target)
