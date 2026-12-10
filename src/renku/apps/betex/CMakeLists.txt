renku_port_program(BeTeX)
target_include_directories(renku_port_BeTeX PRIVATE
	${CMAKE_CURRENT_SOURCE_DIR}/Src/Headers
	${CMAKE_CURRENT_SOURCE_DIR}/Src/Headers/iconheaders
	${CMAKE_CURRENT_SOURCE_DIR}/Src/Source)
if(TARGET BeTeX)
	target_include_directories(BeTeX PRIVATE
		${CMAKE_CURRENT_SOURCE_DIR}/Src/Headers
		${CMAKE_CURRENT_SOURCE_DIR}/Src/Headers/iconheaders
		${CMAKE_CURRENT_SOURCE_DIR}/Src/Source)
endif()
