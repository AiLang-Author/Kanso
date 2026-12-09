renku_port_program(MediaConverter)
# The shared module exists only when programs are linked. The archive file
# avoids pulling renku_media's public interface kit in beside libbe.
if(TARGET MediaConverter)
	target_link_libraries(MediaConverter PRIVATE
		$<TARGET_FILE:renku_media>
		renku_media_plugin)
endif()
