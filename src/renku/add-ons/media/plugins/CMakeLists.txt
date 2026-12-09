# Four ffmpeg pieces. Each add-on links one library: demux (libavformat),
# one decoder (libavcodec), resample (libswresample), scale (libswscale).
# avutil is the utility base those libraries already need. avfilter,
# avdevice and postproc are not linked.

find_package(PkgConfig)
if(NOT PKG_CONFIG_FOUND)
	message(STATUS "renku media plugins: skipping, pkg-config not found")
	return()
endif()

pkg_check_modules(AVCODEC libavcodec)
pkg_check_modules(AVFORMAT libavformat)
pkg_check_modules(AVUTIL libavutil)
pkg_check_modules(SWRESAMPLE libswresample)
pkg_check_modules(SWSCALE libswscale)

if(NOT AVCODEC_FOUND OR NOT AVFORMAT_FOUND OR NOT AVUTIL_FOUND
		OR NOT SWRESAMPLE_FOUND OR NOT SWSCALE_FOUND)
	message(STATUS "renku media plugins: skipping, ffmpeg libraries not found")
	return()
endif()

if(CMAKE_CROSSCOMPILING)
	if(NOT CMAKE_SYSROOT OR AVCODEC_INCLUDE_DIRS MATCHES "^/usr/")
		message(STATUS
			"renku media plugins: skipping, cross pkg-config points at the host")
		return()
	endif()
endif()

find_package(Threads REQUIRED)

set(plugin_dir "${CMAKE_BINARY_DIR}/renku-addons/media/plugins")
set(helper_dir "${CMAKE_BINARY_DIR}/renku-addons/media/helpers")
set(ffmpeg_includes
	${AVCODEC_INCLUDE_DIRS}
	${AVFORMAT_INCLUDE_DIRS}
	${AVUTIL_INCLUDE_DIRS}
	${SWRESAMPLE_INCLUDE_DIRS}
	${SWSCALE_INCLUDE_DIRS})
set(plugin_includes
	${CMAKE_CURRENT_SOURCE_DIR}
	${CMAKE_CURRENT_SOURCE_DIR}/common
	${CMAKE_CURRENT_SOURCE_DIR}/decode
	${RENKU_SOURCE_DIR}/libs/include/flat
	${ffmpeg_includes})

function(renku_addon target output_dir output_name)
	set_target_properties(${target} PROPERTIES
		PREFIX ""
		OUTPUT_NAME "${output_name}"
		SUFFIX ".so"
		LIBRARY_OUTPUT_DIRECTORY "${output_dir}")
	target_include_directories(${target} PRIVATE ${plugin_includes})
	renku_configure_kit(${target})
	target_link_options(${target} PRIVATE "-Wl,-z,defs")
	set_property(TARGET ${target} APPEND PROPERTY BUILD_RPATH
		"${RENKU_LIB_DIR}"
		"${CMAKE_BINARY_DIR}/src/renku/libs/librenku")
	set_property(TARGET ${target} PROPERTY INSTALL_RPATH "/usr/lib")
endfunction()

add_library(renku_codec_obj OBJECT
	common/HelperLoad.cpp
	common/DecodeLoop.cpp
	decode/DecoderAddOn.cpp)
target_include_directories(renku_codec_obj PRIVATE ${plugin_includes})
renku_configure_kit(renku_codec_obj)
target_link_libraries(renku_codec_obj PUBLIC Threads::Threads)

function(renku_one_decoder short codec pretty)
	set(target "decoder_${short}")
	add_library(${target} MODULE decode/RegisterDecoder.cpp
		$<TARGET_OBJECTS:renku_codec_obj>)
	target_compile_definitions(${target} PRIVATE
		"RENKU_CODEC_ID=${codec}"
		"RENKU_CODEC_SHORT=\"${short}\""
		"RENKU_CODEC_PRETTY=\"${pretty}\"")
	renku_addon(${target} "${plugin_dir}" "${short}_decoder")
	target_link_libraries(${target} PRIVATE
		renku_be renku_media_plugin renku Threads::Threads
		${AVCODEC_LIBRARIES} ${AVUTIL_LIBRARIES})
endfunction()

renku_one_decoder(mp3 AV_CODEC_ID_MP3 "MP3")
renku_one_decoder(aac AV_CODEC_ID_AAC "AAC")
renku_one_decoder(vorbis AV_CODEC_ID_VORBIS "Vorbis")
renku_one_decoder(opus AV_CODEC_ID_OPUS "Opus")
renku_one_decoder(flac AV_CODEC_ID_FLAC "FLAC")
renku_one_decoder(pcm_s16le AV_CODEC_ID_PCM_S16LE "PCM 16-bit")
renku_one_decoder(h264 AV_CODEC_ID_H264 "H.264")
renku_one_decoder(hevc AV_CODEC_ID_HEVC "HEVC")
renku_one_decoder(vp9 AV_CODEC_ID_VP9 "VP9")
renku_one_decoder(av1 AV_CODEC_ID_AV1 "AV1")

add_library(demux MODULE demux/Demux.cpp)
renku_addon(demux "${plugin_dir}" "demux")
target_link_libraries(demux PRIVATE
	renku_be renku_media_plugin renku Threads::Threads
	${AVFORMAT_LIBRARIES} ${AVCODEC_LIBRARIES} ${AVUTIL_LIBRARIES})

add_library(vorbis_encoder MODULE encode/VorbisEncoder.cpp)
renku_addon(vorbis_encoder "${plugin_dir}" "vorbis_encoder")
target_link_libraries(vorbis_encoder PRIVATE
	renku_be renku_media_plugin renku Threads::Threads
	${AVCODEC_LIBRARIES} ${AVUTIL_LIBRARIES})

add_library(renku_resample MODULE resample/Resample.cpp)
renku_addon(renku_resample "${helper_dir}" "librenku_resample")
target_link_libraries(renku_resample PRIVATE
	Threads::Threads ${SWRESAMPLE_LIBRARIES} ${AVUTIL_LIBRARIES})

add_library(renku_scale MODULE scale/Scale.cpp)
renku_addon(renku_scale "${helper_dir}" "librenku_scale")
target_link_libraries(renku_scale PRIVATE
	Threads::Threads ${SWSCALE_LIBRARIES} ${AVUTIL_LIBRARIES})

add_library(au_reader MODULE au/AuReader.cpp)
renku_addon(au_reader "${plugin_dir}" "au_reader")
target_link_libraries(au_reader PRIVATE renku_be renku_media_plugin renku)

add_library(raw_decoder MODULE raw/RawDecoder.cpp)
renku_addon(raw_decoder "${plugin_dir}" "raw_decoder")
target_link_libraries(raw_decoder PRIVATE renku_be renku_media_plugin renku)

set(RENKU_MEDIA_PLUGINS
	decoder_mp3 decoder_aac decoder_vorbis decoder_opus decoder_flac
	decoder_pcm_s16le decoder_h264 decoder_hevc decoder_vp9 decoder_av1
	demux vorbis_encoder au_reader raw_decoder
	renku_resample renku_scale)

if(RENKU_BUILD_TESTS AND TARGET GTest::gtest_main)
	pkg_check_modules(CODEC_TEST_ICU REQUIRED IMPORTED_TARGET icu-uc icu-i18n)
	add_executable(codec_plugin_test tests/CodecPluginTest.cpp)
	target_include_directories(codec_plugin_test PRIVATE
		${plugin_includes}
		${RENKU_SOURCE_DIR}/kits/media)
	target_compile_definitions(codec_plugin_test PRIVATE
		"RENKU_PLUGIN_DIR=\"${plugin_dir}\""
		"RENKU_HELPER_DIR=\"${helper_dir}\""
		"RENKU_FIXTURE_DIR=\"${CMAKE_CURRENT_SOURCE_DIR}/fixtures\"")
	target_link_libraries(codec_plugin_test PRIVATE
		-Wl,--start-group
		$<TARGET_FILE:renku_media>
		$<TARGET_FILE:renku_locale>
		-Wl,--end-group
		renku_media_plugin
		renku_be
		renku
		PkgConfig::CODEC_TEST_ICU
		GTest::gtest_main
		Threads::Threads
		m)
	set_property(TARGET codec_plugin_test APPEND PROPERTY BUILD_RPATH
		"${RENKU_LIB_DIR}"
		"${CMAKE_BINARY_DIR}/src/renku/libs/librenku")
	renku_configure_kit(codec_plugin_test)
	target_link_options(codec_plugin_test PRIVATE "-Wl,-z,defs")
	add_dependencies(codec_plugin_test ${RENKU_MEDIA_PLUGINS})
	gtest_discover_tests(codec_plugin_test
		DISCOVERY_MODE PRE_TEST
		PROPERTIES LABELS "media")
endif()
