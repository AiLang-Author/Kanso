add_library(renku_mail_daemon STATIC
	DefaultNotifier.cpp
	DeskbarView.cpp
	ErrorLogWindow.cpp
	LEDAnimation.cpp
	MailDaemonApplication.cpp
)
target_include_directories(renku_mail_daemon PUBLIC
	${CMAKE_CURRENT_SOURCE_DIR}
	${RENKU_SOURCE_DIR}/libs/include/flat
	${RENKU_SOURCE_DIR}/kits/mail
	${RENKU_SOURCE_DIR}/kits/tracker
)
renku_configure_kit(renku_mail_daemon)
target_link_libraries(renku_mail_daemon PUBLIC renku_mail renku_tracker)

if(RENKU_LINK_PROGRAMS)
	# Deskbar load_add_on maps /usr/bin/mail_daemon onto this module.
	# A full PIE has no lib/renku/apps DT_NEEDED entry, so the tray
	# icon never appears. Same split as renku_port_program, without
	# a second archive of these sources (the link probe already
	# whole-archives renku_mail_daemon).
	add_library(mail_daemon SHARED main.cpp)
	target_include_directories(mail_daemon PRIVATE
		${CMAKE_CURRENT_SOURCE_DIR}
		${RENKU_SOURCE_DIR}/libs/include/flat
		${RENKU_SOURCE_DIR}/kits/mail
		${RENKU_SOURCE_DIR}/kits/tracker
	)
	renku_configure_kit(mail_daemon)
	set_target_properties(mail_daemon PROPERTIES
		PREFIX ""
		OUTPUT_NAME "mail_daemon"
		SUFFIX ".so"
		LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib/renku/apps")
	set_property(TARGET mail_daemon PROPERTY RENKU_EXTRA_LIBS
		"renku_bnetapi;renku_tracker_so;renku_translation_so")
	set_property(TARGET mail_daemon PROPERTY RENKU_APP_OUTPUT "mail_daemon")
	set_property(TARGET mail_daemon PROPERTY RENKU_APP_EXE "renku_bin_mail_daemon")
	set_property(GLOBAL APPEND PROPERTY RENKU_PORTED_APPS "mail_daemon")

	set(stub "${CMAKE_BINARY_DIR}/renku_app_main_stub.c")
	if(NOT EXISTS "${stub}")
		file(WRITE "${stub}"
"extern int renku_app_main(int argc, char **argv);
int main(int argc, char **argv)
{
	return renku_app_main(argc, argv);
}
")
	endif()
	add_executable(renku_bin_mail_daemon "${stub}")
	renku_add_resources(renku_bin_mail_daemon
		mail_daemon.rdef DeskbarViewIcons.rdef)
endif()
