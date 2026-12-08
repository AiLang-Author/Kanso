renku_port_program(Notifications
    LIBS renku_tracker_so renku_translation_so
)

set(_notify_src ${HAIKU_SOURCE_DIR}/src/servers/notification)
set(_notify_inc ${HAIKU_SOURCE_DIR}/headers/private)
foreach(_target renku_port_Notifications Notifications)
	if(TARGET ${_target})
		target_include_directories(${_target} BEFORE PRIVATE
			${_notify_inc}/notification)
		target_include_directories(${_target} PRIVATE
			${_notify_inc}
			${_notify_inc}/notification)
		target_sources(${_target} PRIVATE
			${_notify_src}/AppUsage.cpp
			${_notify_src}/NotificationReceived.cpp
			${_notify_src}/Notifications.cpp)
		set_source_files_properties(${_notify_src}/NotificationReceived.cpp
			PROPERTIES COMPILE_OPTIONS "-include;time.h")
	endif()
endforeach()
unset(_notify_src)
unset(_notify_inc)
unset(_target)
