kanso_port_program(Input
)

foreach(_target kanso_port_Input Input)
	if(TARGET ${_target})
		target_include_directories(${_target} PRIVATE
			${KANSO_SOURCE_DIR}/servers/input_server/include
			${HAIKU_SOURCE_DIR}/headers/private/input
			${HAIKU_SOURCE_DIR}/headers/os/add-ons/input_server)
	endif()
endforeach()
unset(_target)
