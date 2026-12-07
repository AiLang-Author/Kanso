add_executable(trk_tests
	trk_tests.cpp
	TRK_LoaderErrorTest.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/../RenkuPause.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/../RenkuTrash.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/../RenkuVolumes.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/../RenkuLoaderError.cpp
)
target_include_directories(trk_tests PRIVATE
	${CMAKE_CURRENT_SOURCE_DIR}/..
	${RENKU_SOURCE_DIR}/libs/include/flat
)
target_compile_features(trk_tests PRIVATE cxx_std_17)
target_compile_options(trk_tests PRIVATE -std=c++17 -Wno-multichar)
find_package(Threads REQUIRED)
target_link_libraries(trk_tests PRIVATE GTest::gtest_main Threads::Threads)
include(GoogleTest)
gtest_discover_tests(trk_tests)

# menu_tests links the static tracker archive. renku_tracker_so is created
# later, with a version script, and is not used here.
add_executable(menu_tests MENU_VirtualDirectoryTest.cpp)
target_include_directories(menu_tests PRIVATE
	${CMAKE_CURRENT_SOURCE_DIR}/..
	${RENKU_SOURCE_DIR}/libs/include/flat
)
target_compile_features(menu_tests PRIVATE cxx_std_17)
target_compile_options(menu_tests PRIVATE -std=c++17 -Wno-multichar)
target_compile_definitions(menu_tests PRIVATE
	RENKU_MENU_ENTRIES="${CMAKE_SOURCE_DIR}/src/renku/data/deskbar/menu_entries"
	RENKU_DESKBAR_CATEGORIES="${CMAKE_SOURCE_DIR}/src/renku/data/deskbar/categories"
	RENKU_DESKBAR_LINKS="${CMAKE_SOURCE_DIR}/scripts/renku-deskbar-links.sh"
)
find_package(PkgConfig REQUIRED)
pkg_check_modules(MENU_TEST_ICU REQUIRED IMPORTED_TARGET icu-uc icu-i18n)
add_dependencies(menu_tests
	renku_tracker renku_interface renku_shared renku_locale
	renku_translation renku_textencoding renku_app renku_storage
	renku_support renku_icon renku_agg renku)
target_link_libraries(menu_tests PRIVATE
	-Wl,--start-group
	"$<TARGET_FILE:renku_tracker>"
	"$<TARGET_FILE:renku_interface>"
	"$<TARGET_FILE:renku_shared>"
	"$<TARGET_FILE:renku_locale>"
	"$<TARGET_FILE:renku_translation>"
	"$<TARGET_FILE:renku_textencoding>"
	"$<TARGET_FILE:renku_app>"
	"$<TARGET_FILE:renku_storage>"
	"$<TARGET_FILE:renku_support>"
	"$<TARGET_FILE:renku_icon>"
	"$<TARGET_FILE:renku_agg>"
	-Wl,--end-group
	renku
	PkgConfig::MENU_TEST_ICU
	GTest::gtest_main
	Threads::Threads)
gtest_discover_tests(menu_tests)
