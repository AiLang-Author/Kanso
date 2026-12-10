kanso_port_program(SerialConnect
    LIBS kanso_tracker_so
)

foreach(_target kanso_port_SerialConnect SerialConnect)
	if(TARGET ${_target})
		target_include_directories(${_target} PRIVATE
			${CMAKE_CURRENT_SOURCE_DIR}/libvterm/include
			${CMAKE_CURRENT_SOURCE_DIR}/libvterm/src)
	endif()
endforeach()
unset(_target)
