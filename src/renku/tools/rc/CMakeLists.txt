# renku-rc: host resource compiler. The guest build never compiles this;
# it consumes a prebuilt binary via -DRENKU_RC.

find_program(RENKU_FLEX flex
	HINTS "$ENV{HOME}/renku-br/host/bin" "$ENV{RENKU_BR_OUT}/host/bin")
find_program(RENKU_BISON bison
	HINTS "$ENV{HOME}/renku-br/host/bin" "$ENV{RENKU_BR_OUT}/host/bin")
if(NOT RENKU_FLEX OR NOT RENKU_BISON)
	message(FATAL_ERROR
		"renku-rc needs flex and bison, and neither is on PATH. "
		"Buildroot's host-flex and host-bison are in "
		"$ENV{HOME}/renku-br/host/bin (or $$RENKU_BR_OUT/host/bin). "
		"Put that directory on PATH and reconfigure. Do not apt-install them.")
endif()

set(RC_GEN "${CMAKE_CURRENT_BINARY_DIR}/gen")
file(MAKE_DIRECTORY "${RC_GEN}")

add_custom_command(
	OUTPUT "${RC_GEN}/parser.cpp" "${RC_GEN}/parser.hpp"
	COMMAND ${RENKU_BISON} -d
		"--defines=${RC_GEN}/parser.hpp"
		-o "${RC_GEN}/parser.cpp"
		"${CMAKE_CURRENT_SOURCE_DIR}/parser.y"
	DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/parser.y"
	VERBATIM
	COMMENT "bison parser.y"
)

add_custom_command(
	OUTPUT "${RC_GEN}/lexer.cpp"
	COMMAND ${RENKU_FLEX} -o "${RC_GEN}/lexer.cpp"
		"${CMAKE_CURRENT_SOURCE_DIR}/lexer.l"
	DEPENDS
		"${CMAKE_CURRENT_SOURCE_DIR}/lexer.l"
		"${RC_GEN}/parser.hpp"
	VERBATIM
	COMMENT "flex lexer.l"
)

add_executable(renku-rc
	rc.cpp
	compile.cpp
	decompile.cpp
	rdef.cpp
	"${RC_GEN}/parser.cpp"
	"${RC_GEN}/lexer.cpp"
)
set_target_properties(renku-rc PROPERTIES
	RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}"
)
target_include_directories(renku-rc PRIVATE
	"${CMAKE_CURRENT_SOURCE_DIR}"
	"${RC_GEN}"
	"${RENKU_SOURCE_DIR}/libs/include/flat"
	"${RENKU_SOURCE_DIR}/kits/support"
	"${RENKU_SOURCE_DIR}/kits/storage"
	"${RENKU_SOURCE_DIR}/kits/app"
)
target_compile_features(renku-rc PRIVATE cxx_std_17)
target_compile_options(renku-rc PRIVATE
	-Wno-multichar
	-Wno-sign-compare
	-Wno-unused-function
	-Wno-unused-variable
	-Wno-unused-parameter
	-Wno-free-nonheap-object
)
# Storage and app reference interface and icon, and interface references app.
# One pass over the static archives cannot close that cycle. Link the
# archive files, not the CMake targets: renku_shared's usage requirements
# pull renku_translation, and that edge cycles back into this group.
find_package(PkgConfig REQUIRED)
# IMPORTED_TARGET keeps the -L directory pkg-config reports. The bare
# library names resolve to the system ICU, which does not match the
# headers the host buildroot pkg-config selected.
pkg_check_modules(RC_ICU REQUIRED IMPORTED_TARGET icu-uc icu-i18n)
add_dependencies(renku-rc
	renku_interface renku_icon renku_locale renku_agg
	renku_app renku_storage renku_support renku_shared renku)
target_link_libraries(renku-rc PRIVATE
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
	PkgConfig::RC_ICU)
target_link_options(renku-rc PRIVATE "-Wl,-z,defs")
# Host ICU (the buildroot host package) lives in <prefix>/lib. The
# installed tool is <prefix>/bin/renku-rc. System ICU needs no extra path.
if(RC_ICU_LIBRARY_DIRS)
	set_property(TARGET renku-rc APPEND PROPERTY BUILD_RPATH "${RC_ICU_LIBRARY_DIRS}")
endif()
set_property(TARGET renku-rc APPEND PROPERTY INSTALL_RPATH "\$ORIGIN/../lib")
install(TARGETS renku LIBRARY DESTINATION lib)
install(TARGETS renku-rc RUNTIME DESTINATION bin)
