renku_port_program(Shortcuts
    LIBS renku_tracker_so
)

foreach(_target renku_port_Shortcuts Shortcuts)
	if(TARGET ${_target})
		target_include_directories(${_target} PRIVATE
			${HAIKU_SOURCE_DIR}/headers/os
			${HAIKU_SOURCE_DIR}/headers/os/drivers
			${HAIKU_SOURCE_DIR}/headers/os/add-ons/input_server
			${HAIKU_SOURCE_DIR}/src/add-ons/input_server/filters/shortcut_catcher)
		target_sources(${_target} PRIVATE
			${HAIKU_SOURCE_DIR}/src/add-ons/input_server/filters/shortcut_catcher/CommandActuators.cpp
			${HAIKU_SOURCE_DIR}/src/add-ons/input_server/filters/shortcut_catcher/KeyInfos.cpp
			${HAIKU_SOURCE_DIR}/src/add-ons/input_server/filters/shortcut_catcher/ParseCommandLine.cpp)
	endif()
endforeach()
unset(_target)
