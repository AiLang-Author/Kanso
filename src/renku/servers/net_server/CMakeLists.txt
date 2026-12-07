add_library(renku_net_server STATIC
	AutoconfigClient.cpp
	AutoconfigLooper.cpp
	DHCPClient.cpp
	NetServer.cpp
)
target_include_directories(renku_net_server PUBLIC
	${CMAKE_CURRENT_SOURCE_DIR}
)
target_include_directories(renku_net_server PRIVATE
	${RENKU_SOURCE_DIR}/libs/include/flat
	${RENKU_SOURCE_DIR}/kits/network/libnetapi
	${RENKU_SOURCE_DIR}/kits/support
	${RENKU_SOURCE_DIR}/kits/app
)
renku_configure_kit(renku_net_server)
target_link_libraries(renku_net_server PUBLIC renku_network)

if(RENKU_LINK_PROGRAMS)
	add_executable(net_server main.cpp)
	target_include_directories(net_server PRIVATE
		${CMAKE_CURRENT_SOURCE_DIR}
		${RENKU_SOURCE_DIR}/libs/include/flat
	)
	target_compile_features(net_server PRIVATE cxx_std_17)
	target_link_libraries(net_server PRIVATE renku_net_server)
endif()
