add_test(NAME selfhost_jobs
	COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/jobs_test.sh)
set_tests_properties(selfhost_jobs PROPERTIES
	WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
