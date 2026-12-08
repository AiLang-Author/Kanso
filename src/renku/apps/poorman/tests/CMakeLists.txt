add_executable(renku_poorman_tests
	HttpdRequestTest.cpp
	../libhttpd/libhttpd.c
	../libhttpd/match.c
	../libhttpd/tdate_parse.c
)
target_include_directories(renku_poorman_tests PRIVATE
	${CMAKE_CURRENT_SOURCE_DIR}/..
	${CMAKE_CURRENT_SOURCE_DIR}/../libhttpd
	${RENKU_SOURCE_DIR}/libs/include/flat
)
target_compile_definitions(renku_poorman_tests PRIVATE
	HAVE__PROGNAME=1
	HAVE_FCNTL_H=1
	HAVE_GRP_H=1
	HAVE_MEMORY_H=1
	HAVE_POLL_H=1
	HAVE_SYS_POLL_H=1
	TIME_WITH_SYS_TIME=1
	HAVE_DIRENT_H=1
	HAVE_STRERROR=1
	HAVE_WAITPID=1
	HAVE_VSNPRINTF=1
	HAVE_SETSID=1
	HAVE_SIGSET=1
	HAVE_ATOLL=1
	HAVE_UNISTD_H=1
	HAVE_GETPAGESIZE=1
	HAVE_MMAP=1
	HAVE_SELECT=1
	HAVE_POLL=1
	HAVE_TM_GMTOFF=1
	HAVE_SOCKLENT=1
	HAVE_INT64T=1
)
target_link_libraries(renku_poorman_tests PRIVATE GTest::gtest_main crypt)
target_compile_features(renku_poorman_tests PRIVATE cxx_std_17)
include(GoogleTest)
gtest_discover_tests(renku_poorman_tests)
