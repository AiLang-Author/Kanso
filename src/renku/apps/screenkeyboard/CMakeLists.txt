# The on-screen keyboard is the input device add-on. Output name screen_keyboard.
# Installed path contains input_server/devices.
renku_port_addon(ScreenKeyboard
	KIND devices
	OUTPUT_NAME screen_keyboard
	SOURCES
		KeyboardDevice.cpp
		KeyboardHandler.cpp
		KeyboardWindow.cpp
		Translation.cpp
)
