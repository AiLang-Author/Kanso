add_executable(rsrc_probe rsrc_probe.cpp)
target_compile_features(rsrc_probe PRIVATE cxx_std_17)
renku_add_resources(rsrc_probe rsrc_probe.rdef)

add_executable(storage_rsrc_tests ResourceFileTest.cpp)
target_include_directories(storage_rsrc_tests PRIVATE
	${RENKU_SOURCE_DIR}/libs/include/flat
)
target_compile_features(storage_rsrc_tests PRIVATE cxx_std_17)
target_compile_options(storage_rsrc_tests PRIVATE -Wno-multichar)
target_compile_definitions(storage_rsrc_tests PRIVATE
	RENKU_RSRC_PROBE="$<TARGET_FILE:rsrc_probe>"
	RENKU_RC="$<TARGET_FILE:renku-rc>"
	RENKU_DESKBAR_RDEF="${RENKU_SOURCE_DIR}/apps/Deskbar/Deskbar.rdef"
	RENKU_EMPTY_ELF="$<TARGET_FILE:storage_rsrc_tests>"
)
find_package(Threads REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_check_modules(RSRC_TEST_ICU REQUIRED IMPORTED_TARGET icu-uc icu-i18n)
# Same static closure as renku-rc. Linking the CMake targets pulls
# renku_translation through renku_shared and CMake rejects that cycle.
# This binary stays free of .haiku.rsrc: it is the empty-ELF fixture.
add_dependencies(storage_rsrc_tests
	rsrc_probe renku-rc
	renku_interface renku_icon renku_locale renku_agg
	renku_app renku_storage renku_support renku_shared renku)
target_link_libraries(storage_rsrc_tests PRIVATE
	-Wl,--start-group
	"$<TARGET_FILE:renku_interface>"
	"$<TARGET_FILE:renku_icon>"
	"$<TARGET_FILE:renku_locale>"
	"$<TARGET_FILE:renku_agg>"
	"$<TARGET_FILE:renku_app>"
	"$<TARGET_FILE:renku_storage>"
	"$<TARGET_FILE:renku_support>"
	"$<TARGET_FILE:renku_shared>"
	-Wl,--end-group
	renku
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
	${RENKU_SOURCE_DIR}/libs/include/flat
	${RENKU_SOURCE_DIR}/libs/librenku
)
target_link_libraries(storage_ref_wire_tests PRIVATE
	renku_be
	renku
	GTest::gtest_main
)
gtest_discover_tests(storage_ref_wire_tests DISCOVERY_MODE PRE_TEST)
