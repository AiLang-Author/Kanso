find_package(PkgConfig REQUIRED)
pkg_check_modules(BLKID REQUIRED blkid)

add_library(kanso_mount STATIC
	mount_util.cpp
	MountServerApp.cpp
)
target_include_directories(kanso_mount PRIVATE
	${CMAKE_CURRENT_SOURCE_DIR}
	${BLKID_INCLUDE_DIRS}
	${KANSO_SOURCE_DIR}/libs/include/flat
	${KANSO_SOURCE_DIR}/libs/libkanso
	${KANSO_SOURCE_DIR}/kits/tracker
	${KANSO_SOURCE_DIR}/kits/app
	${KANSO_SOURCE_DIR}/kits/support
)
kanso_configure_kit(kanso_mount)

if(KANSO_LINK_PROGRAMS)
	add_executable(mount_server main.cpp)
	target_include_directories(mount_server PRIVATE
		${CMAKE_CURRENT_SOURCE_DIR}
		${KANSO_SOURCE_DIR}/libs/include/flat
	)
	target_compile_features(mount_server PRIVATE cxx_std_17)
	kanso_add_resources(mount_server mount_server.rdef)
endif()
