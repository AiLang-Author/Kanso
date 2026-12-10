# Preflet sources include headers from shared/ by quoted name.
# The filter is a separate input_server add-on.
renku_port_program(BamKeys
    RDEFS preflet/BamKeys.rdef
    EXCLUDE input_filter/BKFilterState.cpp
        input_filter/BamKeysFilter.cpp
        input_filter/InfoWindow.cpp
)
target_include_directories(renku_port_BamKeys PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/preflet
    ${CMAKE_CURRENT_SOURCE_DIR}/shared)
if(TARGET BamKeys)
    target_include_directories(BamKeys PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/preflet
        ${CMAKE_CURRENT_SOURCE_DIR}/shared)
endif()

# Installed path contains input_server/filters.
renku_port_addon(BamKeysFilter
    KIND filters
    SOURCES
        input_filter/BKFilterState.cpp
        input_filter/BamKeysFilter.cpp
        input_filter/InfoWindow.cpp
        shared/MessagePort.cpp
        shared/BKKeyView.cpp
        shared/Prefs.cpp
    INCLUDES
        ${CMAKE_CURRENT_SOURCE_DIR}/shared
        ${CMAKE_CURRENT_SOURCE_DIR}/input_filter
)
