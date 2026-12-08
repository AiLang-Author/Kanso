renku_port_program(Screen
)

# GTF timing. The rest of libaccelerantscommon is EDID and i2c, which this
# panel does not call. Mode changes still go through BScreen::SetMode, and
# the framebuffer returns B_NOT_SUPPORTED.
set(_timing
	${HAIKU_SOURCE_DIR}/src/add-ons/accelerants/common/compute_display_timing.cpp)
target_sources(renku_port_Screen PRIVATE ${_timing})
target_sources(Screen PRIVATE ${_timing})
foreach(_target renku_port_Screen Screen)
	target_include_directories(${_target} PRIVATE
		${HAIKU_SOURCE_DIR}/headers/private/graphics/common
		${HAIKU_SOURCE_DIR}/headers/private/graphics/radeon)
endforeach()
unset(_timing)
unset(_target)
