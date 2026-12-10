kanso_port_program(Kanso3d OUTPUT_NAME Kanso3d
	LIBS kanso_gl kanso_glu_so kanso_translation_so)
# Kanso's Jamfile puts mesh/ and texture/ on SEARCH_SOURCE, so the sources
# include "StaticMesh.h" and "BitmapTexture.h" by bare name.
if(TARGET Kanso3d)
	foreach(tgt Kanso3d kanso_port_Kanso3d)
		target_include_directories(${tgt} PRIVATE
			${CMAKE_CURRENT_SOURCE_DIR}/mesh
			${CMAKE_CURRENT_SOURCE_DIR}/texture)
	endforeach()
	# Media Kit symbols (BMediaFile) come from the static archive. Linking the
	# target would pull a second interface kit in beside libbe.
	target_link_libraries(Kanso3d PRIVATE $<TARGET_FILE:kanso_media>)
	add_dependencies(Kanso3d kanso_media)
endif()
