kanso_port_program(DeskbarPreferences
)

foreach(_target kanso_port_DeskbarPreferences DeskbarPreferences)
	if(TARGET ${_target})
		target_include_directories(${_target} PRIVATE
			${KANSO_SOURCE_DIR}/apps/Deskbar)
	endif()
endforeach()
unset(_target)
