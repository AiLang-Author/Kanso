# KansoDepot. The visible name is KansoDepot. Install and uninstall stay the
# G40 stub. Quoted includes stay on -iquote so a local TabView.h or Language.h
# does not hide the kit header.

set(_depot_quotes
	${CMAKE_CURRENT_SOURCE_DIR}
	${CMAKE_CURRENT_SOURCE_DIR}/edits_generic
	${CMAKE_CURRENT_SOURCE_DIR}/icon
	${CMAKE_CURRENT_SOURCE_DIR}/model
	${CMAKE_CURRENT_SOURCE_DIR}/packagemanagement
	${CMAKE_CURRENT_SOURCE_DIR}/packagemodel
	${CMAKE_CURRENT_SOURCE_DIR}/process
	${CMAKE_CURRENT_SOURCE_DIR}/server
	${CMAKE_CURRENT_SOURCE_DIR}/server/generated
	${CMAKE_CURRENT_SOURCE_DIR}/tar
	${CMAKE_CURRENT_SOURCE_DIR}/textview
	${CMAKE_CURRENT_SOURCE_DIR}/ui
	${CMAKE_CURRENT_SOURCE_DIR}/ui_generic
	${CMAKE_CURRENT_SOURCE_DIR}/util
)

kanso_port_program(KansoDepot
	OUTPUT_NAME KansoDepot
	RDEFS KansoDepot.rdef
)

set(_depot_isystem
	${HAIKU_SOURCE_DIR}/headers/os
	${HAIKU_SOURCE_DIR}/headers/private
	${HAIKU_SOURCE_DIR}/headers/private/netservices
)

target_include_directories(kanso_port_KansoDepot PRIVATE ${_depot_isystem})
foreach(_dir IN LISTS _depot_quotes)
	target_compile_options(kanso_port_KansoDepot PRIVATE "SHELL:-iquote ${_dir}")
endforeach()

if(TARGET KansoDepot)
	target_include_directories(KansoDepot PRIVATE ${_depot_isystem})
	foreach(_dir IN LISTS _depot_quotes)
		target_compile_options(KansoDepot PRIVATE "SHELL:-iquote ${_dir}")
	endforeach()
endif()
