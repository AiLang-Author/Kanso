renku_port_program(RawAes
    OUTPUT_NAME rawaes
)
target_include_directories(renku_port_RawAes PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/aes)
if(TARGET RawAes)
    target_include_directories(RawAes PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/aes)
endif()
