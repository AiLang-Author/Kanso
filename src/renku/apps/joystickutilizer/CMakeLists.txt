renku_port_program(JoystickUtilizer
	EXCLUDE input_device/InputDevice.cpp
)

# Installed path contains input_server/devices.
renku_port_addon(JoystickUtilizerDevice
	KIND devices
	SOURCES
		input_device/InputDevice.cpp
		constants.cpp
		JoystickSettings.cpp
	INCLUDES ${CMAKE_CURRENT_SOURCE_DIR}
)
