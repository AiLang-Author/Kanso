kanso_port_program(Backgrounds
    LIBS kanso_tracker_so kanso_translation_so
)

foreach(_target kanso_port_Backgrounds Backgrounds)
	if(TARGET ${_target})
		target_include_directories(${_target} PRIVATE
			${KANSO_SOURCE_DIR}/preferences/screen)
	endif()
endforeach()
unset(_target)
