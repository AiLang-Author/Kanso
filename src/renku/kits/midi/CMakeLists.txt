# MIDI roster. One object, backed by the Linux sequencer. PipeWire when
# its sequencer name exists, otherwise the ALSA sequencer. No midi_server
# and no kernel drivers.
add_library(renku_midi STATIC linux/MidiRoster.cpp)
target_include_directories(renku_midi PRIVATE
	${RENKU_SOURCE_DIR}/libs/include/flat
	${CMAKE_CURRENT_SOURCE_DIR}
	${RENKU_SOURCE_DIR}/kits/support
	${RENKU_SOURCE_DIR}/kits/app
)
renku_configure_kit(renku_midi)
find_library(RENKU_ASOUND asound REQUIRED)
target_link_libraries(renku_midi PUBLIC renku_app ${RENKU_ASOUND})
