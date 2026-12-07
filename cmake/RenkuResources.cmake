# renku_add_resources(<target> <rdef>...)
#
# Compile the .rdef files with the host renku-rc and attach the resource
# file as a non-allocated .haiku.rsrc section after the target links.
# Called from the directory that created the target: add_custom_command(TARGET)
# is only legal there.

function(renku_add_resources target)
	if(NOT TARGET ${target})
		message(FATAL_ERROR "renku_add_resources: no target '${target}'")
	endif()
	if(ARGC LESS 2)
		message(FATAL_ERROR "renku_add_resources: ${target} has no rdef files")
	endif()
	get_property(already TARGET ${target} PROPERTY RENKU_RSRC_ATTACHED)
	if(already)
		message(FATAL_ERROR
			"renku_add_resources: ${target} already has resources")
	endif()

	if(NOT CMAKE_OBJCOPY)
		message(FATAL_ERROR
			"CMAKE_OBJCOPY is not set; cannot add the .haiku.rsrc section.")
	endif()

	if(RENKU_RC)
		set(rc_tool "${RENKU_RC}")
	elseif(CMAKE_CROSSCOMPILING)
		message(FATAL_ERROR
			"This is a cross build and -DRENKU_RC is not set. "
			"Pass the host renku-rc binary "
			"(-DRENKU_RC=$(HOST_DIR)/bin/renku-rc, or the "
			"build-host-tools/renku-rc path scripts/renku-dev.sh uses).")
	else()
		# The executable is created later in the top-level list. The
		# generator expression becomes a build edge once that target exists.
		set(rc_tool "$<TARGET_FILE:renku-rc>")
	endif()

	set(rdefs)
	set(includes)
	foreach(rdef IN LISTS ARGN)
		if(NOT IS_ABSOLUTE "${rdef}")
			set(rdef "${CMAKE_CURRENT_SOURCE_DIR}/${rdef}")
		endif()
		if(NOT EXISTS "${rdef}")
			message(FATAL_ERROR "renku_add_resources: missing ${rdef}")
		endif()
		list(APPEND rdefs "${rdef}")
		get_filename_component(dir "${rdef}" DIRECTORY)
		list(APPEND includes "-I${dir}")
	endforeach()
	list(REMOVE_DUPLICATES includes)
	set_property(TARGET ${target} PROPERTY RENKU_RDEFS "${rdefs}")
	set_property(TARGET ${target} PROPERTY RENKU_RSRC_ATTACHED ON)

	set(rsrc "${CMAKE_BINARY_DIR}/rsrc/${target}.rsrc")
	file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/rsrc")

	set(rc_depends ${rdefs})
	if(TARGET renku-rc)
		list(APPEND rc_depends renku-rc)
	endif()

	add_custom_command(
		OUTPUT "${rsrc}"
		COMMAND /bin/bash "${CMAKE_SOURCE_DIR}/cmake/renku-rc-compile.sh"
			"${CMAKE_C_COMPILER}"
			"${rc_tool}"
			"${rsrc}"
			${includes}
			--
			${rdefs}
		DEPENDS ${rc_depends}
		VERBATIM
		COMMENT "renku-rc ${target}"
	)
	add_custom_target(${target}_haiku_rsrc DEPENDS "${rsrc}")
	add_dependencies(${target} ${target}_haiku_rsrc)
	set_property(TARGET ${target} APPEND PROPERTY LINK_DEPENDS "${rsrc}")
	add_custom_command(TARGET ${target} POST_BUILD
		COMMAND "${CMAKE_OBJCOPY}"
			--add-section ".haiku.rsrc=${rsrc}"
			--set-section-flags .haiku.rsrc=readonly,noload
			"$<TARGET_FILE:${target}>"
		VERBATIM
		COMMENT "objcopy .haiku.rsrc ${target}"
	)
	set_property(GLOBAL APPEND PROPERTY RENKU_RESOURCE_TARGETS "${target}")
endfunction()

# When renku-rc is built in this tree, every recorded resource target has
# to wait for it. Cross builds pass -DRENKU_RC and have no such target.
function(renku_attach_recorded_resources)
	if(NOT TARGET renku-rc)
		return()
	endif()
	get_property(targets GLOBAL PROPERTY RENKU_RESOURCE_TARGETS)
	if(NOT targets)
		return()
	endif()
	list(REMOVE_DUPLICATES targets)
	foreach(target IN LISTS targets)
		if(TARGET ${target}_haiku_rsrc)
			add_dependencies(${target}_haiku_rsrc renku-rc)
		endif()
	endforeach()
endfunction()
