file(GLOB SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp")
add_library(renku_deskbar STATIC ${SOURCES})
target_include_directories(renku_deskbar PRIVATE
	${CMAKE_CURRENT_SOURCE_DIR}
	${RENKU_SOURCE_DIR}/libs/include/flat
	${RENKU_SOURCE_DIR}/kits/tracker
	${RENKU_SOURCE_DIR}/kits/support
	${RENKU_SOURCE_DIR}/kits/app
	${RENKU_SOURCE_DIR}/kits/shared
)
target_compile_definitions(renku_deskbar PRIVATE
	RENKU_STATIC_ARCHIVE
	DB_ADDONS
	MOUNT_MENU_IN_DESKBAR
	_INCLUDES_CLASS_DEVICE_MAP=1
	_SUPPORTS_RESOURCES=1
	_SUPPORTS_FEATURE_SCRIPTING=1
	_SHOW_CALENDAR_MENU_WINDOW=1
)
renku_configure_kit(renku_deskbar)
target_link_libraries(renku_deskbar PUBLIC renku_tracker renku_interface renku_shared)

if(RENKU_LINK_PROGRAMS)
	add_executable(Deskbar ${SOURCES})
	target_include_directories(Deskbar PRIVATE
		${CMAKE_CURRENT_SOURCE_DIR}
		${RENKU_SOURCE_DIR}/libs/include/flat
		${RENKU_SOURCE_DIR}/kits/tracker
		${RENKU_SOURCE_DIR}/kits/support
		${RENKU_SOURCE_DIR}/kits/app
		${RENKU_SOURCE_DIR}/kits/shared
	)
	target_compile_definitions(Deskbar PRIVATE
		DB_ADDONS
		MOUNT_MENU_IN_DESKBAR
		_INCLUDES_CLASS_DEVICE_MAP=1
		_SUPPORTS_RESOURCES=1
		_SUPPORTS_FEATURE_SCRIPTING=1
		_SHOW_CALENDAR_MENU_WINDOW=1
	)
	renku_configure_kit(Deskbar)
	target_link_libraries(Deskbar PRIVATE renku_tracker renku_interface renku_shared)
endif()
