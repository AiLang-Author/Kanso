# Mail daemon add-ons. Same shape as the translators: MODULE, no suffix,
# -z defs. spam_filter scripts the spamdbm server; it does not link it.
set(KANSO_MAIL_ADDONS "${CMAKE_BINARY_DIR}/kanso-addons/mail_daemon")

function(kanso_mail_addon target output_name subdir)
	cmake_parse_arguments(PARSE_ARGV 3 ARG "" "" "SOURCES;RESOURCES")
	set(abs)
	foreach(src IN LISTS ARG_SOURCES)
		list(APPEND abs "${CMAKE_CURRENT_SOURCE_DIR}/${src}")
	endforeach()
	add_library(${target} MODULE ${abs})
	set(dest "${KANSO_MAIL_ADDONS}/${subdir}")
	file(MAKE_DIRECTORY "${dest}")
	set_target_properties(${target} PROPERTIES
		PREFIX ""
		SUFFIX ""
		OUTPUT_NAME "${output_name}"
		LIBRARY_OUTPUT_DIRECTORY "${dest}"
		NO_SONAME ON)
	target_link_options(${target} PRIVATE "-Wl,-z,defs")
	kanso_configure_kit(${target})
	kanso_catalog_stub(${target})
	target_include_directories(${target} PRIVATE
		${KANSO_SOURCE_DIR}/libs/include/flat
		${KANSO_SOURCE_DIR}/kits/mail
		${CMAKE_CURRENT_SOURCE_DIR}
		${CMAKE_CURRENT_SOURCE_DIR}/inbound_protocols/imap
		${CMAKE_CURRENT_SOURCE_DIR}/inbound_protocols/imap/imap_lib
		${CMAKE_CURRENT_SOURCE_DIR}/inbound_protocols/pop3
		${CMAKE_CURRENT_SOURCE_DIR}/outbound_protocols/smtp
		${CMAKE_CURRENT_SOURCE_DIR}/inbound_filters/match_header
		${CMAKE_CURRENT_SOURCE_DIR}/inbound_filters/notifier
		${CMAKE_CURRENT_SOURCE_DIR}/inbound_filters/spam_filter
		${CMAKE_CURRENT_SOURCE_DIR}/outbound_filters/fortune)
	# The archive path, not the CMake target. The target's private edges
	# are the static kits, and those .o files carry LIBBE_BASE .symver
	# directives. libbe.so already exports them.
	kanso_whole_archive(${target} kanso_mail)
	target_link_libraries(${target} PRIVATE
		kanso_be kanso_bnetapi kanso_tracker_so kanso_translation_so kanso)
	if(ARG_RESOURCES)
		kanso_add_resources(${target} ${ARG_RESOURCES})
	endif()
endfunction()

kanso_mail_addon(mail_imap IMAP inbound_protocols
	SOURCES
		inbound_protocols/imap/ConfigView.cpp
		inbound_protocols/imap/FolderConfigWindow.cpp
		inbound_protocols/imap/IMAPConnectionWorker.cpp
		inbound_protocols/imap/IMAPFolder.cpp
		inbound_protocols/imap/IMAPMailbox.cpp
		inbound_protocols/imap/IMAPProtocol.cpp
		inbound_protocols/imap/Settings.cpp
		inbound_protocols/imap/Utilities.cpp
		inbound_protocols/imap/imap_lib/Commands.cpp
		inbound_protocols/imap/imap_lib/Protocol.cpp
		inbound_protocols/imap/imap_lib/Response.cpp
	RESOURCES inbound_protocols/imap/IMAP.rdef)

kanso_mail_addon(mail_pop3 POP3 inbound_protocols
	SOURCES
		inbound_protocols/pop3/ConfigView.cpp
		inbound_protocols/pop3/MessageIO.cpp
		inbound_protocols/pop3/POP3.cpp
	RESOURCES inbound_protocols/pop3/POP3.rdef)

kanso_mail_addon(mail_smtp SMTP outbound_protocols
	SOURCES
		outbound_protocols/smtp/ConfigView.cpp
		outbound_protocols/smtp/SMTP.cpp
	RESOURCES outbound_protocols/smtp/SMTP.rdef)

kanso_mail_addon(mail_match_header MatchHeader inbound_filters
	SOURCES
		inbound_filters/match_header/ConfigView.cpp
		inbound_filters/match_header/RuleFilter.cpp
		inbound_filters/match_header/StringMatcher.cpp
	RESOURCES inbound_filters/match_header/MatchHeader.rdef)

kanso_mail_addon(mail_notifier NewMailNotification inbound_filters
	SOURCES
		inbound_filters/notifier/NotifierConfigView.cpp
		inbound_filters/notifier/NotifierFilter.cpp
	RESOURCES inbound_filters/notifier/NotifierFilter.rdef)

kanso_mail_addon(mail_spam_filter SpamFilter inbound_filters
	SOURCES
		inbound_filters/spam_filter/SpamFilter.cpp
		inbound_filters/spam_filter/SpamFilterConfig.cpp
	RESOURCES inbound_filters/spam_filter/SpamFilter.rdef)

kanso_mail_addon(mail_fortune Fortune outbound_filters
	SOURCES
		outbound_filters/fortune/ConfigView.cpp
		outbound_filters/fortune/FortuneFilter.cpp
	RESOURCES outbound_filters/fortune/Fortune.rdef)
