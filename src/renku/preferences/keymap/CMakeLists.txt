renku_port_program(Keymap
    LIBS renku_tracker_so
)

foreach(_target renku_port_Keymap Keymap)
	if(TARGET ${_target})
		target_include_directories(${_target} PRIVATE
			${RENKU_SOURCE_DIR}/servers/input_server/include
			${HAIKU_SOURCE_DIR}/headers/os/add-ons/input_server)
	endif()
endforeach()
unset(_target)
