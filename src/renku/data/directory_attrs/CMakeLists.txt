# Directory attributes (upstream src/data/directory_attrs) and the
# menu_entries file type. scripts/renku-bootattrs.sh writes them at boot.
# xattrs do not survive staging or the dev-loop push.
if(RENKU_RC)
	set(rc_tool "${RENKU_RC}")
elseif(CMAKE_CROSSCOMPILING)
	message(FATAL_ERROR "directory_attrs: cross build without -DRENKU_RC")
else()
	set(rc_tool "$<TARGET_FILE:renku-rc>")
endif()

set(out_root "${CMAKE_BINARY_DIR}/directory_attrs-rsrc")
file(GLOB rdefs CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.rdef")
list(APPEND rdefs
	"${CMAKE_SOURCE_DIR}/src/renku/data/deskbar/menu_entries_type.rdef")
set(outputs)

function(_renku_attr_rc src out)
	set(deps "${src}")
	if(TARGET renku-rc)
		list(APPEND deps renku-rc)
	endif()
	get_filename_component(dir "${out}" DIRECTORY)
	add_custom_command(
		OUTPUT "${out}"
		COMMAND ${CMAKE_COMMAND} -E make_directory "${dir}"
		COMMAND /bin/bash "${CMAKE_SOURCE_DIR}/cmake/renku-rc-compile.sh"
			"${CMAKE_C_COMPILER}" "${rc_tool}" "${out}" -- "${src}"
		DEPENDS ${deps}
		VERBATIM)
endfunction()

foreach(rdef IN LISTS rdefs)
	get_filename_component(name "${rdef}" NAME_WE)
	# The type resource is applied to the text file menu_entries.
	if(name STREQUAL "menu_entries_type")
		set(name "menu_entries")
	endif()
	_renku_attr_rc("${rdef}" "${out_root}/${name}.rsrc")
	list(APPEND outputs "${out_root}/${name}.rsrc")
endforeach()

add_custom_target(renku_directory_attrs ALL DEPENDS ${outputs})
