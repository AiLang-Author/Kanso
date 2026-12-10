# Preflet. The shared object under src/ is the input_server add-on.
renku_port_program(KeyCursor
	OUTPUT_NAME KeyCursor
	RDEFS preflet/KeyCursor.rdef
	DEFINES I_AM_THE_PREFLET
	EXCLUDE src/KeyCursorDevice.cpp src/KeyCursorFilter.cpp
)
target_include_directories(renku_port_KeyCursor PRIVATE
	${CMAKE_CURRENT_SOURCE_DIR}/preflet
	${CMAKE_CURRENT_SOURCE_DIR}/src)
if(TARGET KeyCursor)
	target_include_directories(KeyCursor PRIVATE
		${CMAKE_CURRENT_SOURCE_DIR}/preflet
		${CMAKE_CURRENT_SOURCE_DIR}/src)
endif()

# One image exports instantiate_input_filter and instantiate_input_device.
# input_server tells them apart by the directory the module is installed in.
renku_port_addon(KeyCursorAddOn
	KIND filters devices
	SOURCES
		src/AboutHelpWin.cpp
		src/KeyCursorDevice.cpp
		src/KeyCursorFilter.cpp
		src/Preferences.cpp
		src/ReplicantView.cpp
	INCLUDES ${CMAKE_CURRENT_SOURCE_DIR}/src
)
