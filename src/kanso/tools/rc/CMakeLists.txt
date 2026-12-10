# kanso-rc: host resource compiler. The guest build never compiles this;
# it consumes a prebuilt binary via -DKANSO_RC.

find_program(KANSO_FLEX flex
	HINTS "$ENV{HOME}/kanso-br/host/bin" "$ENV{KANSO_BR_OUT}/host/bin")
find_program(KANSO_BISON bison
	HINTS "$ENV{HOME}/kanso-br/host/bin" "$ENV{KANSO_BR_OUT}/host/bin")
if(NOT KANSO_FLEX OR NOT KANSO_BISON)
	message(FATAL_ERROR
		"kanso-rc needs flex and bison, and neither is on PATH. "
		"Buildroot's host-flex and host-bison are in "
		"$ENV{HOME}/kanso-br/host/bin (or $$KANSO_BR_OUT/host/bin). "
		"Put that directory on PATH and reconfigure. Do not apt-install them.")
endif()

set(RC_GEN "${CMAKE_CURRENT_BINARY_DIR}/gen")
file(MAKE_DIRECTORY "${RC_GEN}")

add_custom_command(
	OUTPUT "${RC_GEN}/parser.cpp" "${RC_GEN}/parser.hpp"
	COMMAND ${KANSO_BISON} -d
		"--defines=${RC_GEN}/parser.hpp"
		-o "${RC_GEN}/parser.cpp"
		"${CMAKE_CURRENT_SOURCE_DIR}/parser.y"
	DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/parser.y"
	VERBATIM
	COMMENT "bison parser.y"
)

add_custom_command(
	OUTPUT "${RC_GEN}/lexer.cpp"
	COMMAND ${KANSO_FLEX} -o "${RC_GEN}/lexer.cpp"
		"${CMAKE_CURRENT_SOURCE_DIR}/lexer.l"
	DEPENDS
		"${CMAKE_CURRENT_SOURCE_DIR}/lexer.l"
		"${RC_GEN}/parser.hpp"
	VERBATIM
	COMMENT "flex lexer.l"
)

add_executable(kanso-rc
	rc.cpp
	compile.cpp
	decompile.cpp
	rdef.cpp
	"${RC_GEN}/parser.cpp"
	"${RC_GEN}/lexer.cpp"
)
set_target_properties(kanso-rc PROPERTIES
	RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}"
)
target_include_directories(kanso-rc PRIVATE
	"${CMAKE_CURRENT_SOURCE_DIR}"
	"${RC_GEN}"
	"${KANSO_SOURCE_DIR}/libs/include/flat"
	"${KANSO_SOURCE_DIR}/kits/support"
	"${KANSO_SOURCE_DIR}/kits/storage"
	"${KANSO_SOURCE_DIR}/kits/app"
)
target_compile_features(kanso-rc PRIVATE cxx_std_17)
target_compile_options(kanso-rc PRIVATE
	-Wno-multichar
	-Wno-sign-compare
	-Wno-unused-function
	-Wno-unused-variable
	-Wno-unused-parameter
	-Wno-free-nonheap-object
)
# Storage and app reference interface and icon, and interface references app.
# One pass over the static archives cannot close that cycle. Link the
# archive files, not the CMake targets: kanso_shared's usage requirements
# pull kanso_translation, and that edge cycles back into this group.
find_package(PkgConfig REQUIRED)
# IMPORTED_TARGET keeps the -L directory pkg-config reports. The bare
# library names resolve to the system ICU, which does not match the
# headers the host buildroot pkg-config selected.
pkg_check_modules(RC_ICU REQUIRED IMPORTED_TARGET icu-uc icu-i18n)
add_dependencies(kanso-rc
	kanso_interface kanso_icon kanso_locale kanso_agg
	kanso_app kanso_storage kanso_support kanso_shared kanso)
target_link_libraries(kanso-rc PRIVATE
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
	PkgConfig::RC_ICU)
target_link_options(kanso-rc PRIVATE "-Wl,-z,defs")
# Host ICU (the buildroot host package) lives in <prefix>/lib. The
# installed tool is <prefix>/bin/kanso-rc. System ICU needs no extra path.
if(RC_ICU_LIBRARY_DIRS)
	set_property(TARGET kanso-rc APPEND PROPERTY BUILD_RPATH "${RC_ICU_LIBRARY_DIRS}")
endif()
set_property(TARGET kanso-rc APPEND PROPERTY INSTALL_RPATH "\$ORIGIN/../lib")
install(TARGETS kanso LIBRARY DESTINATION lib)
install(TARGETS kanso-rc RUNTIME DESTINATION bin)
