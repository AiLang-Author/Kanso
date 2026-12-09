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

add_library(renku_media STATIC ${SOURCES})
target_include_directories(renku_media PRIVATE
	${RENKU_SOURCE_DIR}/libs/include/flat
	${CMAKE_CURRENT_SOURCE_DIR}
	${RENKU_SOURCE_DIR}/kits/support
	${RENKU_SOURCE_DIR}/kits/app
)
renku_configure_kit(renku_media)
target_link_libraries(renku_media PUBLIC renku_interface renku_media_plugin)
