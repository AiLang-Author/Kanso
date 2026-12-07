renku_port_program(FileTypes
    LIBS renku_tracker_so
)

foreach(_target renku_port_FileTypes FileTypes)
	if(TARGET ${_target})
		target_include_directories(${_target} PRIVATE
			${HAIKU_SOURCE_DIR}/headers/libs/icon)
	endif()
endforeach()
unset(_target)
