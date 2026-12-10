file(GLOB MAIL_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp")
add_library(kanso_mail STATIC ${MAIL_SOURCES})
target_include_directories(kanso_mail PUBLIC
	${CMAKE_CURRENT_SOURCE_DIR}
	${KANSO_SOURCE_DIR}/libs/include/flat
)
target_compile_definitions(kanso_mail PRIVATE _BUILDING_mail=1)
kanso_configure_kit(kanso_mail)
# These are the static kits folded into libbe.so and the other shared
# kits. Shared modules must not link this archive as a CMake target:
# a static library still propagates these edges, and the storage objects
# carry LIBBE_BASE .symver directives.
target_link_libraries(kanso_mail PRIVATE
	kanso_app
	kanso_interface
	kanso_storage
	kanso_network
	kanso_textencoding
	kanso_shared
	kanso_tracker
	kanso_locale
)
