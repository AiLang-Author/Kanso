kanso_port_program(FileTypes
    LIBS kanso_tracker_so
)

foreach(_target kanso_port_FileTypes FileTypes)
	if(TARGET ${_target})
		target_include_directories(${_target} PRIVATE
			${HAIKU_SOURCE_DIR}/headers/libs/icon)
	endif()
endforeach()
unset(_target)
