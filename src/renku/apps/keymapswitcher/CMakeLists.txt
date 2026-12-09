renku_port_program(KeymapSwitcher
	EXCLUDE SwitchFilter.cpp
)

# Installed path contains input_server/filters.
renku_port_addon(KeymapSwitcherFilter
	KIND filters
	SOURCES SwitchFilter.cpp Settings.cpp
)
