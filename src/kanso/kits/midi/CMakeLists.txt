# MIDI roster. One object, backed by the Linux sequencer. PipeWire when
# its sequencer name exists, otherwise the ALSA sequencer. No midi_server
# and no kernel drivers.
add_library(kanso_midi STATIC linux/MidiRoster.cpp)
target_include_directories(kanso_midi PRIVATE
	${KANSO_SOURCE_DIR}/libs/include/flat
	${CMAKE_CURRENT_SOURCE_DIR}
	${KANSO_SOURCE_DIR}/kits/support
	${KANSO_SOURCE_DIR}/kits/app
)
kanso_configure_kit(kanso_midi)
find_library(KANSO_ASOUND asound REQUIRED)
target_link_libraries(kanso_midi PUBLIC kanso_app ${KANSO_ASOUND})
