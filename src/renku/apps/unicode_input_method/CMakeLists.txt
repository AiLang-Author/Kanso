# One image exports instantiate_input_method and instantiate_input_filter.
# BInputServerMethod is a BInputServerFilter. The directory selects which
# instantiate function the server calls.
renku_port_addon(UnicodeInputMethod
	KIND methods filters
	SOURCES UnicodeInputServerMethod.cpp
)
