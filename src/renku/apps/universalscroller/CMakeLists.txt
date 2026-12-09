renku_port_program(UniversalScroller
	OUTPUT_NAME Preferences
	EXCLUDE filter/UniversalScroller.cpp filter/instantiator.cpp
)
target_include_directories(renku_port_UniversalScroller PRIVATE
	${CMAKE_CURRENT_SOURCE_DIR}/common
	${CMAKE_CURRENT_SOURCE_DIR}/include
	${CMAKE_CURRENT_SOURCE_DIR}/preferences)
if(TARGET UniversalScroller)
	target_include_directories(UniversalScroller PRIVATE
		${CMAKE_CURRENT_SOURCE_DIR}/common
		${CMAKE_CURRENT_SOURCE_DIR}/include
		${CMAKE_CURRENT_SOURCE_DIR}/preferences)
endif()

# Installed path contains input_server/filters.
renku_port_addon(UniversalScrollerFilter
	KIND filters
	SOURCES
		filter/UniversalScroller.cpp
		filter/instantiator.cpp
		common/ButtonDownCommand.cpp
		common/Configuration.cpp
	INCLUDES
		${CMAKE_CURRENT_SOURCE_DIR}/common
		${CMAKE_CURRENT_SOURCE_DIR}/include
		${CMAKE_CURRENT_SOURCE_DIR}/filter
)
