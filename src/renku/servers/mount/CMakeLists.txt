find_package(PkgConfig REQUIRED)
pkg_check_modules(BLKID REQUIRED blkid)

add_library(renku_mount STATIC
	mount_util.cpp
	MountServerApp.cpp
)
target_include_directories(renku_mount PRIVATE
	${CMAKE_CURRENT_SOURCE_DIR}
	${BLKID_INCLUDE_DIRS}
	${RENKU_SOURCE_DIR}/libs/include/flat
	${RENKU_SOURCE_DIR}/libs/librenku
	${RENKU_SOURCE_DIR}/kits/tracker
	${RENKU_SOURCE_DIR}/kits/app
	${RENKU_SOURCE_DIR}/kits/support
)
renku_configure_kit(renku_mount)

if(RENKU_LINK_PROGRAMS)
	add_executable(mount_server main.cpp)
	target_include_directories(mount_server PRIVATE
		${CMAKE_CURRENT_SOURCE_DIR}
		${RENKU_SOURCE_DIR}/libs/include/flat
	)
	target_compile_features(mount_server PRIVATE cxx_std_17)
	renku_add_resources(mount_server mount_server.rdef)
endif()
