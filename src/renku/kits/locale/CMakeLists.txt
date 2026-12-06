file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp")
add_library(renku_locale STATIC ${SOURCES})
target_include_directories(renku_locale PRIVATE
	${RENKU_SOURCE_DIR}/libs/include/flat
	${CMAKE_CURRENT_SOURCE_DIR}
	${RENKU_SOURCE_DIR}/kits/support
	${RENKU_SOURCE_DIR}/kits/app
)
renku_configure_kit(renku_locale)

find_package(PkgConfig REQUIRED)
pkg_check_modules(ICU REQUIRED icu-uc icu-i18n)
if(ICU_INCLUDE_DIRS)
	target_include_directories(renku_locale PRIVATE ${ICU_INCLUDE_DIRS})
endif()
target_link_libraries(renku_locale PUBLIC renku_app ${ICU_LIBRARIES})
