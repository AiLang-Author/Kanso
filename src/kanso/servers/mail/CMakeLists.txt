add_library(kanso_mail_daemon STATIC
	DefaultNotifier.cpp
	DeskbarView.cpp
	ErrorLogWindow.cpp
	LEDAnimation.cpp
	MailDaemonApplication.cpp
)
target_include_directories(kanso_mail_daemon PUBLIC
	${CMAKE_CURRENT_SOURCE_DIR}
	${KANSO_SOURCE_DIR}/libs/include/flat
	${KANSO_SOURCE_DIR}/kits/mail
	${KANSO_SOURCE_DIR}/kits/tracker
)
kanso_configure_kit(kanso_mail_daemon)
target_link_libraries(kanso_mail_daemon PUBLIC kanso_mail kanso_tracker)

if(KANSO_LINK_PROGRAMS)
	# Deskbar load_add_on maps /usr/bin/mail_daemon onto this module.
	# A full PIE has no lib/kanso/apps DT_NEEDED entry, so the tray
	# icon never appears. Same split as kanso_port_program, without
	# a second archive of these sources (the link probe already
	# whole-archives kanso_mail_daemon).
	add_library(mail_daemon SHARED main.cpp)
	target_include_directories(mail_daemon PRIVATE
		${CMAKE_CURRENT_SOURCE_DIR}
		${KANSO_SOURCE_DIR}/libs/include/flat
		${KANSO_SOURCE_DIR}/kits/mail
		${KANSO_SOURCE_DIR}/kits/tracker
	)
	kanso_configure_kit(mail_daemon)
	set_target_properties(mail_daemon PROPERTIES
		PREFIX ""
		OUTPUT_NAME "mail_daemon"
		SUFFIX ".so"
		LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib/kanso/apps")
	set_property(TARGET mail_daemon PROPERTY KANSO_EXTRA_LIBS
		"kanso_bnetapi;kanso_tracker_so;kanso_translation_so")
	set_property(TARGET mail_daemon PROPERTY KANSO_APP_OUTPUT "mail_daemon")
	set_property(TARGET mail_daemon PROPERTY KANSO_APP_EXE "kanso_bin_mail_daemon")
	set_property(GLOBAL APPEND PROPERTY KANSO_PORTED_APPS "mail_daemon")

	set(stub "${CMAKE_BINARY_DIR}/kanso_app_main_stub.c")
	if(NOT EXISTS "${stub}")
		file(WRITE "${stub}"
"extern int kanso_app_main(int argc, char **argv);
int main(int argc, char **argv)
{
	return kanso_app_main(argc, argv);
}
")
	endif()
	add_executable(kanso_bin_mail_daemon "${stub}")
	kanso_add_resources(kanso_bin_mail_daemon
		mail_daemon.rdef DeskbarViewIcons.rdef)
endif()
