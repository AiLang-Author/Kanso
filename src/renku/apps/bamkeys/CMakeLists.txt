# The input-server filter is a separate add-on and is not in this build.
# Preflet sources include headers from shared/ by quoted name.
renku_port_program(BamKeys
    RDEFS preflet/BamKeys.rdef
)
target_include_directories(renku_port_BamKeys PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/preflet
    ${CMAKE_CURRENT_SOURCE_DIR}/shared)
if(TARGET BamKeys)
    target_include_directories(BamKeys PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/preflet
        ${CMAKE_CURRENT_SOURCE_DIR}/shared)
endif()
