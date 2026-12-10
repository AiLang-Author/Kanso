renku_port_program(Haiku3d OUTPUT_NAME Kanso3d
	LIBS renku_gl renku_glu_so renku_translation_so)
# Haiku's Jamfile puts mesh/ and texture/ on SEARCH_SOURCE, so the sources
# include "StaticMesh.h" and "BitmapTexture.h" by bare name.
if(TARGET Haiku3d)
	foreach(tgt Haiku3d renku_port_Haiku3d)
		target_include_directories(${tgt} PRIVATE
			${CMAKE_CURRENT_SOURCE_DIR}/mesh
			${CMAKE_CURRENT_SOURCE_DIR}/texture)
	endforeach()
	# Media Kit symbols (BMediaFile) come from the static archive. Linking the
	# target would pull a second interface kit in beside libbe.
	target_link_libraries(Haiku3d PRIVATE $<TARGET_FILE:renku_media>)
	add_dependencies(Haiku3d renku_media)
endif()
