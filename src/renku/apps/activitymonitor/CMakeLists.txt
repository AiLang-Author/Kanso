renku_port_program(ActivityMonitor
    LIBS renku_tracker_so renku_bnetapi
)
# The media kit defines BMediaRoster and live_node_info. Link the archive
# file, not the renku_media target: that target's public renku_interface
# would pull a second copy of the interface kit beside libbe.
if(TARGET ActivityMonitor)
	target_link_libraries(ActivityMonitor PRIVATE
		$<TARGET_FILE:renku_media>
		renku_media_plugin)
endif()
