find_package(Threads REQUIRED)

function(roster_launch_app target signature rdef)
	add_executable(${target} LaunchApp.cpp)
	target_compile_definitions(${target} PRIVATE APP_SIGNATURE="${signature}")
	target_include_directories(${target} PRIVATE
		${RENKU_SOURCE_DIR}/libs/include/flat
		${RENKU_SOURCE_DIR}/kits/app
		${RENKU_SOURCE_DIR}/kits/support
		${RENKU_SOURCE_DIR}/kits/storage
	)
	target_link_libraries(${target} PRIVATE renku_be renku)
	renku_program(${target})
	renku_add_resources(${target} ${rdef})
endfunction()

roster_launch_app(roster_launch_multi
	"application/x-vnd.renku-roster-multi" multi.rdef)
roster_launch_app(roster_launch_single
	"application/x-vnd.renku-roster-single" single.rdef)
roster_launch_app(roster_launch_exclusive
	"application/x-vnd.renku-roster-exclusive" exclusive.rdef)

add_executable(deskbar_proto DeskbarProto.cpp)
target_compile_definitions(deskbar_proto PRIVATE
	APP_SIGNATURE="application/x-vnd.Be-TSKB")
target_include_directories(deskbar_proto PRIVATE
	${RENKU_SOURCE_DIR}/libs/include/flat
	${RENKU_SOURCE_DIR}/kits/app
	${RENKU_SOURCE_DIR}/kits/support
)
target_link_libraries(deskbar_proto PRIVATE renku_be renku)
renku_program(deskbar_proto)
renku_add_resources(deskbar_proto deskbar_proto.rdef)

add_executable(roster_launch_tests LaunchTest.cpp)
add_dependencies(roster_launch_tests
	renku_registrar_bin
	roster_launch_multi
	roster_launch_single
	roster_launch_exclusive
	deskbar_proto)
target_compile_features(roster_launch_tests PRIVATE cxx_std_17)
target_compile_options(roster_launch_tests PRIVATE -Wno-multichar)
target_compile_definitions(roster_launch_tests PRIVATE
	ROSTER_LAUNCH_MULTI="$<TARGET_FILE:roster_launch_multi>"
	ROSTER_LAUNCH_SINGLE="$<TARGET_FILE:roster_launch_single>"
	ROSTER_LAUNCH_EXCLUSIVE="$<TARGET_FILE:roster_launch_exclusive>"
	ROSTER_REGISTRAR="$<TARGET_FILE:renku_registrar_bin>"
	DESKBAR_PROTO="$<TARGET_FILE:deskbar_proto>"
)
target_include_directories(roster_launch_tests PRIVATE
	${RENKU_SOURCE_DIR}/libs/include/flat
	${RENKU_SOURCE_DIR}/kits/app
)
target_link_libraries(roster_launch_tests PRIVATE
	renku_be
	renku
	GTest::gtest_main
	Threads::Threads
)
include(GoogleTest)
gtest_discover_tests(roster_launch_tests
	DISCOVERY_MODE PRE_TEST
	PROPERTIES RESOURCE_LOCK roster_registrar
)
