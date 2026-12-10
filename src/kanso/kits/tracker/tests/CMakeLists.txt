add_executable(trk_tests
	trk_tests.cpp
	TRK_LoaderErrorTest.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/../KansoPause.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/../KansoTrash.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/../KansoLoaderError.cpp
)
target_include_directories(trk_tests PRIVATE
	${CMAKE_CURRENT_SOURCE_DIR}/..
	${KANSO_SOURCE_DIR}/libs/include/flat
)
target_compile_features(trk_tests PRIVATE cxx_std_17)
target_compile_options(trk_tests PRIVATE -std=c++17 -Wno-multichar)
find_package(Threads REQUIRED)
target_link_libraries(trk_tests PRIVATE GTest::gtest_main Threads::Threads)
include(GoogleTest)
gtest_discover_tests(trk_tests)

# menu_tests links the static tracker archive. kanso_tracker_so is created
# later, with a version script, and is not used here.
add_executable(menu_tests MENU_VirtualDirectoryTest.cpp)
target_include_directories(menu_tests PRIVATE
	${CMAKE_CURRENT_SOURCE_DIR}/..
	${KANSO_SOURCE_DIR}/libs/include/flat
)
target_compile_features(menu_tests PRIVATE cxx_std_17)
target_compile_options(menu_tests PRIVATE -std=c++17 -Wno-multichar)
target_compile_definitions(menu_tests PRIVATE
	KANSO_MENU_ENTRIES="${CMAKE_SOURCE_DIR}/src/kanso/data/deskbar/menu_entries"
	KANSO_DESKBAR_CATEGORIES="${CMAKE_SOURCE_DIR}/src/kanso/data/deskbar/categories"
	KANSO_DESKBAR_LINKS="${CMAKE_SOURCE_DIR}/scripts/kanso-deskbar-links.sh"
)
find_package(PkgConfig REQUIRED)
pkg_check_modules(MENU_TEST_ICU REQUIRED IMPORTED_TARGET icu-uc icu-i18n)
add_dependencies(menu_tests
	kanso_tracker kanso_interface kanso_shared kanso_locale
	kanso_translation kanso_textencoding kanso_app kanso_storage
	kanso_support kanso_icon kanso_agg kanso)
target_link_libraries(menu_tests PRIVATE
	-Wl,--start-group
	"$<TARGET_FILE:kanso_tracker>"
	"$<TARGET_FILE:kanso_interface>"
	"$<TARGET_FILE:kanso_shared>"
	"$<TARGET_FILE:kanso_locale>"
	"$<TARGET_FILE:kanso_translation>"
	"$<TARGET_FILE:kanso_textencoding>"
	"$<TARGET_FILE:kanso_app>"
	"$<TARGET_FILE:kanso_storage>"
	"$<TARGET_FILE:kanso_support>"
	"$<TARGET_FILE:kanso_icon>"
	"$<TARGET_FILE:kanso_agg>"
	-Wl,--end-group
	kanso
	PkgConfig::MENU_TEST_ICU
	GTest::gtest_main
	Threads::Threads)
gtest_discover_tests(menu_tests)
