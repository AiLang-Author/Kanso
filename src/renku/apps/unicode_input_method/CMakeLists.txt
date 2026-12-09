# Installed path contains input_server/methods. The same file also
# exports instantiate_input_filter.
renku_port_addon(UnicodeInputMethod
	KIND methods
	SOURCES UnicodeInputServerMethod.cpp
)
