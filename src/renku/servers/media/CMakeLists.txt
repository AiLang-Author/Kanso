add_library(renku_media_server STATIC
	MediaServerApp.cpp
)
target_include_directories(renku_media_server PRIVATE
	${CMAKE_CURRENT_SOURCE_DIR}
	${RENKU_SOURCE_DIR}/kits/media
	${RENKU_SOURCE_DIR}/libs/include/flat
	${RENKU_SOURCE_DIR}/libs/librenku
	${RENKU_SOURCE_DIR}/kits/support
	${RENKU_SOURCE_DIR}/kits/app
)
renku_configure_kit(renku_media_server)

if(NOT RENKU_LINK_PROGRAMS)
	return()
endif()

add_executable(media_server main.cpp)
target_include_directories(media_server PRIVATE
	${CMAKE_CURRENT_SOURCE_DIR}
	${RENKU_SOURCE_DIR}/libs/include/flat
)
renku_add_resources(media_server media_server.rdef)

set(_presenter ${RENKU_SOURCE_DIR}/kits/media/presenter)
set(_media ${RENKU_SOURCE_DIR}/kits/media)
add_executable(media_presenter
	${_presenter}/PresenterApp.cpp
	${_presenter}/Engine.cpp
	${_presenter}/MixerNode.cpp
	${_presenter}/DeviceTimeSource.cpp
	${_presenter}/PipeWireBackend.cpp
	${_media}/tools/AlsaPeriod.cpp
)
target_include_directories(media_presenter PRIVATE
	${_presenter}
	${_media}
	${_media}/tools
	${RENKU_SOURCE_DIR}/libs/include/flat
	${RENKU_SOURCE_DIR}/libs/librenku
	${RENKU_SOURCE_DIR}/kits/support
	${RENKU_SOURCE_DIR}/kits/app
)
renku_add_resources(media_presenter ${_presenter}/media_presenter.rdef)

add_executable(renku-audio-policy
	AudioPolicy.cpp
	AudioGraph.cpp
	${_media}/AudioRoute.cpp
)
target_include_directories(renku-audio-policy PRIVATE ${_media})
target_compile_features(renku-audio-policy PRIVATE cxx_std_17)

add_executable(media_check media_check.cpp)
target_include_directories(media_check PRIVATE
	${RENKU_SOURCE_DIR}/libs/include/flat
	${RENKU_SOURCE_DIR}/kits/media
)
target_compile_features(media_check PRIVATE cxx_std_17)

unset(_presenter)
unset(_media)
