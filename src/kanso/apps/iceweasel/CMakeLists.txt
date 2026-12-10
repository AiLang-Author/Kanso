kanso_port_program(Iceweasel
	RDEFS Iceweasel.rdef
)

if(KANSO_BUILD_TESTS AND NOT CMAKE_CROSSCOMPILING)
	add_test(NAME iceweasel_series
		COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/tests/check_series.sh)
endif()
