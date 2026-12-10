# Kanso's system MIME types (src/data/mime_db upstream). Each rdef compiles to
# a resource file; scripts/kanso-bootattrs.sh turns those into the attribute
# database at boot (xattrs don't survive staging or buildroot's rsync).
#   <super>.super        -> mime_db-rsrc/<super>.rsrc
#   <super>/<subtype>    -> mime_db-rsrc/<super>/<subtype>.rsrc
if(KANSO_RC)
	set(rc_tool "${KANSO_RC}")
elseif(CMAKE_CROSSCOMPILING)
	message(FATAL_ERROR "mime_db: cross build without -DKANSO_RC")
else()
	set(rc_tool "$<TARGET_FILE:kanso-rc>")
endif()

set(out_root "${CMAKE_BINARY_DIR}/mime_db-rsrc")
file(GLOB supers CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.super")
set(outputs)

function(_kanso_mimedb_rc src out)
	set(deps "${src}")
	if(TARGET kanso-rc)
		list(APPEND deps kanso-rc)
	endif()
	get_filename_component(dir "${out}" DIRECTORY)
	add_custom_command(
		OUTPUT "${out}"
		COMMAND ${CMAKE_COMMAND} -E make_directory "${dir}"
		COMMAND /bin/sh "${CMAKE_SOURCE_DIR}/cmake/kanso-rc-compile.sh"
			"${CMAKE_C_COMPILER}" "${rc_tool}" "${out}" -- "${src}"
		DEPENDS ${deps}
		VERBATIM)
endfunction()

foreach(super IN LISTS supers)
	get_filename_component(name "${super}" NAME_WE)
	_kanso_mimedb_rc("${super}" "${out_root}/${name}.rsrc")
	list(APPEND outputs "${out_root}/${name}.rsrc")
	file(GLOB subs CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/${name}/*")
	foreach(sub IN LISTS subs)
		# Subtype names can contain dots; keep the whole file name.
		get_filename_component(subname "${sub}" NAME)
		_kanso_mimedb_rc("${sub}" "${out_root}/${name}/${subname}.rsrc")
		list(APPEND outputs "${out_root}/${name}/${subname}.rsrc")
	endforeach()
endforeach()

add_custom_target(kanso_mime_db ALL DEPENDS ${outputs})
