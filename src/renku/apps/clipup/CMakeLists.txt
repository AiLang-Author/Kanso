# ClipUp application. The two filters and the device are input_server add-ons.
renku_port_program(ClipUp
	OUTPUT_NAME ClipUp
	EXCLUDE input_filter/InputFilter.cpp
		input_filter_ctrlv/InputFilter.cpp
		input_device/InputDevice.cpp
)
target_include_directories(renku_port_ClipUp PRIVATE
	${CMAKE_CURRENT_SOURCE_DIR}/Main
	${CMAKE_CURRENT_SOURCE_DIR}/Menu)
if(TARGET ClipUp)
	target_include_directories(ClipUp PRIVATE
		${CMAKE_CURRENT_SOURCE_DIR}/Main
		${CMAKE_CURRENT_SOURCE_DIR}/Menu)
endif()

# Installed path contains input_server/filters.
renku_port_addon(ClipUpFilter
	KIND filters
	SOURCES input_filter/InputFilter.cpp
)
renku_port_addon(ClipUpFilterCtrlV
	KIND filters
	SOURCES input_filter_ctrlv/InputFilter.cpp
)
# Installed path contains input_server/devices.
renku_port_addon(ClipUpDevice
	KIND devices
	SOURCES input_device/InputDevice.cpp
)
