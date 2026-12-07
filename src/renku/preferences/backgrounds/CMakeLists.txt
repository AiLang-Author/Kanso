renku_port_program(Backgrounds
    LIBS renku_tracker_so renku_translation_so
)

foreach(_target renku_port_Backgrounds Backgrounds)
	if(TARGET ${_target})
		target_include_directories(${_target} PRIVATE
			${RENKU_SOURCE_DIR}/preferences/screen)
	endif()
endforeach()
unset(_target)
