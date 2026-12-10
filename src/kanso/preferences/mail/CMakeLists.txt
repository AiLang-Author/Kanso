kanso_port_program(Email
	OUTPUT_NAME "E-mail"
	LIBS kanso_mail kanso_bnetapi kanso_tracker_so kanso_translation_so
	RDEFS e-mail.rdef
	EXCLUDE "ProviderInfo/.*"
)
# get_passwd / set_passwd live in the kit's private mail_crypt.h.
foreach(_mail_pref_target kanso_port_Email Email)
	if(TARGET ${_mail_pref_target})
		target_include_directories(${_mail_pref_target} PRIVATE
			${KANSO_SOURCE_DIR}/kits/mail)
	endif()
endforeach()
