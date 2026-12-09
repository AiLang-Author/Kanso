file(GLOB MAIL_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp")
add_library(renku_mail STATIC ${MAIL_SOURCES})
target_include_directories(renku_mail PUBLIC
	${CMAKE_CURRENT_SOURCE_DIR}
	${RENKU_SOURCE_DIR}/libs/include/flat
)
target_compile_definitions(renku_mail PRIVATE _BUILDING_mail=1)
renku_configure_kit(renku_mail)
# These are the static kits folded into libbe.so and the other shared
# kits. Shared modules must not link this archive as a CMake target:
# a static library still propagates these edges, and the storage objects
# carry LIBBE_BASE .symver directives.
target_link_libraries(renku_mail PRIVATE
	renku_app
	renku_interface
	renku_storage
	renku_network
	renku_textencoding
	renku_shared
	renku_tracker
	renku_locale
)
