# Kanso translators as loadable add-ons. Names match the upstream packages
# (STXTTranslator, PNGTranslator, ...) and carry no .so suffix.
# Deferred, not built: avif (libavif), jpeg2000 (jasper), raw (libraw),
# icns (libicns, jasper, libpng), wonderbrush (zlib).

include(${CMAKE_SOURCE_DIR}/cmake/KansoTranslators.cmake)

add_library(kanso_translators_utils STATIC
	shared/BaseTranslator.cpp
	shared/StreamBuffer.cpp
	shared/TranslatorSettings.cpp
	shared/TranslatorWindow.cpp)
kanso_configure_kit(kanso_translators_utils)
target_include_directories(kanso_translators_utils PUBLIC
	${KANSO_SOURCE_DIR}/libs/include/flat
	${CMAKE_CURRENT_SOURCE_DIR}/shared)

# Tier 1. No libraries beyond the kits.
kanso_translator(tran_stxt STXTTranslator UTILS
	SOURCES stxt/STXTMain.cpp stxt/STXTTranslator.cpp stxt/STXTView.cpp
	RESOURCES stxt/STXTTranslator.rdef)
kanso_translator(tran_rtf RTFTranslator UTILS
	SOURCES rtf/main.cpp rtf/ConfigView.cpp rtf/convert.cpp rtf/RTF.cpp
		rtf/RTFTranslator.cpp
	INCLUDES ${HAIKU_SOURCE_DIR}/headers/private
	RESOURCES rtf/RTFTranslator.rdef)
kanso_translator(tran_bmp BMPTranslator UTILS
	SOURCES bmp/BMPMain.cpp bmp/BMPTranslator.cpp bmp/BMPView.cpp
	RESOURCES bmp/BMPTranslator.rdef)
kanso_translator(tran_ppm PPMTranslator
	SOURCES ppm/PPMMain.cpp ppm/PPMTranslator.cpp ppm/colorspace.cpp
	RESOURCES ppm/PPMTranslator.rdef)
kanso_translator(tran_tga TGATranslator UTILS
	SOURCES tga/TGAMain.cpp tga/TGATranslator.cpp tga/TGAView.cpp
	RESOURCES tga/TGATranslator.rdef)
kanso_translator(tran_gif GIFTranslator UTILS
	SOURCES gif/GIFTranslator.cpp gif/GIFView.cpp gif/GIFLoad.cpp
		gif/LoadPalette.cpp gif/GIFSave.cpp gif/SavePalette.cpp gif/SFHash.cpp
	RESOURCES gif/GIFTranslator.rdef)
kanso_translator(tran_hvif HVIFTranslator UTILS
	SOURCES hvif/HVIFMain.cpp hvif/HVIFTranslator.cpp hvif/HVIFView.cpp
	RESOURCES hvif/HVIFTranslator.rdef)
kanso_translator(tran_ico ICOTranslator UTILS
	SOURCES ico/main.cpp ico/ICOTranslator.cpp ico/ConfigView.cpp ico/ICO.cpp
	RESOURCES ico/ICOTranslator.rdef)
kanso_translator(tran_pcx PCXTranslator UTILS
	SOURCES pcx/main.cpp pcx/PCXTranslator.cpp pcx/ConfigView.cpp pcx/PCX.cpp
	RESOURCES pcx/PCXTranslator.rdef)
kanso_translator(tran_sgi SGITranslator UTILS
	SOURCES sgi/SGIImage.cpp sgi/SGIMain.cpp sgi/SGITranslator.cpp sgi/SGIView.cpp
	RESOURCES sgi/SGITranslator.rdef)
kanso_translator(tran_psd PSDTranslator UTILS
	SOURCES psd/PSDTranslatorApp.cpp psd/PSDTranslator.cpp psd/PSDLoader.cpp
		psd/PSDWriter.cpp psd/DataArray.cpp psd/ConfigView.cpp
	RESOURCES psd/PSDTranslator.rdef)

# Tier 2. Skipped, with a configure message, when the host library is absent.
kanso_translator(tran_png PNGTranslator UTILS
	SOURCES png/PNGMain.cpp png/PNGTranslator.cpp png/PNGView.cpp
	PKGS libpng
	LIBS z
	RESOURCES png/PNGTranslator.rdef)
kanso_translator(tran_jpeg JPEGTranslator UTILS
	SOURCES jpeg/be_jdatadst.cpp jpeg/be_jdatasrc.cpp jpeg/be_jerror.cpp
		jpeg/exif_parser.cpp jpeg/JPEGTranslator.cpp
	PKGS libjpeg
	RESOURCES jpeg/JPEGTranslator.rdef)
kanso_translator(tran_tiff TIFFTranslator UTILS
	SOURCES tiff/TIFFMain.cpp tiff/TIFFTranslator.cpp tiff/TIFFView.cpp
	PKGS libtiff-4
	RESOURCES tiff/TIFFTranslator.rdef)
kanso_translator(tran_webp WebPTranslator UTILS
	SOURCES webp/main.cpp webp/WebPTranslator.cpp webp/ConfigView.cpp
	PKGS libwebp
	RESOURCES webp/WebPTranslator.rdef)

if(KANSO_BUILD_TESTS AND TARGET GTest::gtest_main)
	add_subdirectory(tests)
endif()
