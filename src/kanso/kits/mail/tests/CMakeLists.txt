# Host checks for the mail kit and the IMAP parser. The kit directory is
# configured before GTest and the shared kits exist.
set(MAIL_IMAP_LIB
	${KANSO_SOURCE_DIR}/add-ons/mail_daemon/inbound_protocols/imap/imap_lib)

add_executable(mail_kit_tests
	MimeRoundTripTest.cpp
	ImapScriptTest.cpp
	${MAIL_IMAP_LIB}/Response.cpp)
target_include_directories(mail_kit_tests PRIVATE
	${KANSO_SOURCE_DIR}/kits/mail
	${KANSO_SOURCE_DIR}/libs/include/flat
	${MAIL_IMAP_LIB})
target_compile_definitions(mail_kit_tests PRIVATE
	MAIL_FIXTURE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/fixtures")
target_compile_features(mail_kit_tests PRIVATE cxx_std_17)
target_compile_options(mail_kit_tests PRIVATE -Wno-multichar)
# Archive path, not the CMake target, so the static kit edges (and their
# LIBBE_BASE .symver objects) stay out. Not --whole-archive: the UI
# objects call the per-image GetCatalog() stub this binary does not need.
add_dependencies(mail_kit_tests kanso_mail)
set_property(TARGET mail_kit_tests APPEND PROPERTY
	LINK_DEPENDS "$<TARGET_FILE:kanso_mail>")
target_link_libraries(mail_kit_tests PRIVATE
	"$<TARGET_FILE:kanso_mail>"
	kanso_be kanso_bnetapi kanso_tracker_so kanso_translation_so kanso
	GTest::gtest_main)
include(GoogleTest)
gtest_discover_tests(mail_kit_tests DISCOVERY_MODE PRE_TEST)
