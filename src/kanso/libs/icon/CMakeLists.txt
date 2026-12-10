# Kanso libicon (BIconUtils and the flat-icon renderer). Static lib, not
# part of libkanso. Depends on kanso_agg. Sources stay in haiku-upstream.

set(ICON_SRC ${HAIKU_SOURCE_DIR}/src/libs/icon)
set(ICON_SOURCES
	${ICON_SRC}/flat_icon/FlatIconFormat.cpp
	${ICON_SRC}/flat_icon/FlatIconImporter.cpp
	${ICON_SRC}/flat_icon/LittleEndianBuffer.cpp
	${ICON_SRC}/flat_icon/PathCommandQueue.cpp
	${ICON_SRC}/message/Defines.cpp
	${ICON_SRC}/message/MessageImporter.cpp
	${ICON_SRC}/shape/PathSourceShape.cpp
	${ICON_SRC}/shape/ReferenceImage.cpp
	${ICON_SRC}/shape/Shape.cpp
	${ICON_SRC}/shape/VectorPath.cpp
	${ICON_SRC}/style/GradientTransformable.cpp
	${ICON_SRC}/style/Style.cpp
	${ICON_SRC}/transformable/Transformable.cpp
	${ICON_SRC}/transformer/AffineTransformer.cpp
	${ICON_SRC}/transformer/CompoundStyleTransformer.cpp
	${ICON_SRC}/transformer/ContourTransformer.cpp
	${ICON_SRC}/transformer/PathSource.cpp
	${ICON_SRC}/transformer/PerspectiveTransformer.cpp
	${ICON_SRC}/transformer/StrokeTransformer.cpp
	${ICON_SRC}/transformer/StyleTransformer.cpp
	${ICON_SRC}/transformer/TransformerFactory.cpp
	${ICON_SRC}/Icon.cpp
	${ICON_SRC}/IconRenderer.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/IconUtils.cpp
)

add_library(kanso_icon STATIC ${ICON_SOURCES})
target_include_directories(kanso_icon PRIVATE
	${ICON_SRC}
	${ICON_SRC}/flat_icon
	${ICON_SRC}/generic
	${ICON_SRC}/message
	${ICON_SRC}/shape
	${ICON_SRC}/style
	${ICON_SRC}/transformable
	${ICON_SRC}/transformer
	${HAIKU_SOURCE_DIR}/headers/libs/agg
	${HAIKU_SOURCE_DIR}/headers/libs/icon
	${KANSO_SOURCE_DIR}/libs/include/flat
)
kanso_configure_kit(kanso_icon)
target_link_libraries(kanso_icon PUBLIC kanso_agg)
