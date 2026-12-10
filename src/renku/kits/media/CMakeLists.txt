file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp")
# Plugin bases live in one shared library. Add-ons subclass them, and
# AddOnManager dynamic_casts the instance, so the app and the add-on must
# share one typeinfo. These files used to be inside the static archive.
list(FILTER SOURCES EXCLUDE REGEX
	".*/(MediaPlugin|DecoderPlugin|ReaderPlugin|WriterPlugin|EncoderPlugin)\\.cpp$")

add_library(renku_media_plugin SHARED
	MediaPlugin.cpp
	DecoderPlugin.cpp
	ReaderPlugin.cpp
	WriterPlugin.cpp
	EncoderPlugin.cpp
)
target_include_directories(renku_media_plugin PRIVATE
	${RENKU_SOURCE_DIR}/libs/include/flat
	${CMAKE_CURRENT_SOURCE_DIR}
)
renku_configure_kit(renku_media_plugin)
set_target_properties(renku_media_plugin PROPERTIES
	LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/renku-lib"
	BUILD_RPATH "${CMAKE_BINARY_DIR}/src/renku/libs/librenku"
	INSTALL_RPATH "/usr/lib")
target_link_options(renku_media_plugin PRIVATE "-Wl,-z,defs")
target_link_libraries(renku_media_plugin PRIVATE renku)

list(FILTER SOURCES EXCLUDE REGEX "/tests/")
list(FILTER SOURCES EXCLUDE REGEX "/tools/")
# The presenter executable owns the device. Its sources stay out of this
# archive so a sound library is not a link-probe dependency.
list(FILTER SOURCES EXCLUDE REGEX "/presenter/")
add_library(renku_media STATIC ${SOURCES})
target_include_directories(renku_media PRIVATE
	${RENKU_SOURCE_DIR}/libs/include/flat
	${CMAKE_CURRENT_SOURCE_DIR}
	${RENKU_SOURCE_DIR}/kits/support
	${RENKU_SOURCE_DIR}/kits/app
	${RENKU_SOURCE_DIR}/libs/librenku
)
renku_configure_kit(renku_media)
target_link_libraries(renku_media PUBLIC renku_interface renku_media_plugin)

find_library(RENKU_ASOUND asound)
if(RENKU_ASOUND)
	add_executable(media_tone
		tools/media_tone.cpp
		tools/AlsaPeriod.cpp
		ConnectionRing.cpp
		MixPeriod.cpp
		WavPcm.cpp
		DeviceClock.cpp
	)
	target_include_directories(media_tone PRIVATE
		${CMAKE_CURRENT_SOURCE_DIR}
		${CMAKE_CURRENT_SOURCE_DIR}/tools
		${RENKU_SOURCE_DIR}/libs/include/flat
		${RENKU_SOURCE_DIR}/libs/librenku
	)
	target_link_libraries(media_tone PRIVATE ${RENKU_ASOUND} m)
	target_compile_options(media_tone PRIVATE -Wall -Wextra -Wno-multichar)
	set_target_properties(media_tone PROPERTIES
		CXX_STANDARD 17
		CXX_STANDARD_REQUIRED ON
		CXX_EXTENSIONS OFF
	)
endif()

# Host playback worker. The guest image does not link libav yet, and a
# cross build must not pick up the host .pc files.
if(NOT CMAKE_CROSSCOMPILING)
	find_package(PkgConfig QUIET)
	if(PKG_CONFIG_FOUND)
		pkg_check_modules(RENKU_AV libavformat libavcodec libswresample
			libavutil)
	endif()
endif()
if(RENKU_AV_FOUND)
	add_executable(media_codec
		tools/media_codec.cpp
		ConnectionRing.cpp
	)
	target_include_directories(media_codec PRIVATE
		${CMAKE_CURRENT_SOURCE_DIR}
		${RENKU_SOURCE_DIR}/libs/include/flat
		${RENKU_SOURCE_DIR}/libs/librenku
		${RENKU_AV_INCLUDE_DIRS}
	)
	target_link_libraries(media_codec PRIVATE ${RENKU_AV_LIBRARIES} m)
	target_compile_options(media_codec PRIVATE -Wall -Wextra -Wno-multichar
		${RENKU_AV_CFLAGS_OTHER})
	set_target_properties(media_codec PROPERTIES
		CXX_STANDARD 17
		CXX_STANDARD_REQUIRED ON
	)
endif()
