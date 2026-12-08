renku_port_program(Network
    LIBS renku_bnetapi
)

foreach(_target renku_port_Network Network)
	if(TARGET ${_target})
		target_include_directories(${_target} PRIVATE
			${HAIKU_SOURCE_DIR}/headers/os/add-ons/network_settings
			${RENKU_SOURCE_DIR}/apps/networkstatus)
		target_sources(${_target} PRIVATE
			${RENKU_SOURCE_DIR}/apps/networkstatus/WirelessNetworkMenuItem.cpp
			${RENKU_SOURCE_DIR}/apps/networkstatus/RadioView.cpp)
	endif()
endforeach()
unset(_target)
