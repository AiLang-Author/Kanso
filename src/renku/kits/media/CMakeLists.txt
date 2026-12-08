file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp")
list(FILTER SOURCES EXCLUDE REGEX "/tests/")
list(FILTER SOURCES EXCLUDE REGEX "/tools/")
add_library(renku_media STATIC ${SOURCES})
target_include_directories(renku_media PRIVATE
	${RENKU_SOURCE_DIR}/libs/include/flat
	${CMAKE_CURRENT_SOURCE_DIR}
	${RENKU_SOURCE_DIR}/kits/support
	${RENKU_SOURCE_DIR}/kits/app
	${RENKU_SOURCE_DIR}/libs/librenku
)
renku_configure_kit(renku_media)
target_link_libraries(renku_media PUBLIC renku_interface)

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
