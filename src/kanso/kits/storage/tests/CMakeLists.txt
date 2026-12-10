add_executable(rsrc_probe rsrc_probe.cpp)
target_compile_features(rsrc_probe PRIVATE cxx_std_17)
kanso_add_resources(rsrc_probe rsrc_probe.rdef)

add_executable(storage_rsrc_tests ResourceFileTest.cpp)
target_include_directories(storage_rsrc_tests PRIVATE
	${KANSO_SOURCE_DIR}/libs/include/flat
)
target_compile_features(storage_rsrc_tests PRIVATE cxx_std_17)
target_compile_options(storage_rsrc_tests PRIVATE -Wno-multichar)
target_compile_definitions(storage_rsrc_tests PRIVATE
	KANSO_RSRC_PROBE="$<TARGET_FILE:rsrc_probe>"
	KANSO_RC="$<TARGET_FILE:kanso-rc>"
	KANSO_DESKBAR_RDEF="${KANSO_SOURCE_DIR}/apps/Deskbar/Deskbar.rdef"
	KANSO_EMPTY_ELF="$<TARGET_FILE:storage_rsrc_tests>"
)
find_package(Threads REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_check_modules(RSRC_TEST_ICU REQUIRED IMPORTED_TARGET icu-uc icu-i18n)
# Same static closure as kanso-rc. Linking the CMake targets pulls
# kanso_translation through kanso_shared and CMake rejects that cycle.
# This binary stays free of .kanso.rsrc: it is the empty-ELF fixture.
add_dependencies(storage_rsrc_tests
	rsrc_probe kanso-rc
	kanso_interface kanso_icon kanso_locale kanso_agg
	kanso_app kanso_storage kanso_support kanso_shared kanso)
target_link_libraries(storage_rsrc_tests PRIVATE
	-Wl,--start-group
	"$<TARGET_FILE:kanso_interface>"
	"$<TARGET_FILE:kanso_icon>"
	"$<TARGET_FILE:kanso_locale>"
	"$<TARGET_FILE:kanso_agg>"
	"$<TARGET_FILE:kanso_app>"
	"$<TARGET_FILE:kanso_storage>"
	"$<TARGET_FILE:kanso_support>"
	"$<TARGET_FILE:kanso_shared>"
	-Wl,--end-group
	kanso
	PkgConfig::RSRC_TEST_ICU
	GTest::gtest_main
	Threads::Threads)
include(GoogleTest)
gtest_discover_tests(storage_rsrc_tests)

# entry_ref crosses processes with its directory path (fs/compat_types.h).
add_executable(storage_ref_wire_tests RefWireTest.cpp VolDiskTest.cpp)
target_compile_features(storage_ref_wire_tests PRIVATE cxx_std_17)
target_compile_options(storage_ref_wire_tests PRIVATE -Wno-multichar)
target_include_directories(storage_ref_wire_tests PRIVATE
	${KANSO_SOURCE_DIR}/libs/include/flat
	${KANSO_SOURCE_DIR}/libs/libkanso
)
target_link_libraries(storage_ref_wire_tests PRIVATE
	kanso_be
	kanso
	GTest::gtest_main
)
gtest_discover_tests(storage_ref_wire_tests DISCOVERY_MODE PRE_TEST)
