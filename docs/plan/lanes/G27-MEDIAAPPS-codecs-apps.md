# Grok 27: codecs and media apps (lane MEDIAAPPS)

Lane: `MEDIAAPPS`. Directories: new `src/renku/add-ons/media/plugins/` (the ffmpeg
plugin, `raw_decoder`, `au_reader`), new app directories for the apps below, the
defconfig and `config/buildroot/package/renku/` (ffmpeg only),
`src/renku/data/deskbar/categories`, their tests and `docs/plan/API_DIFFERENCES.md`.
Task IDs: MEDIA-020 and up.
Work in `~/renku-wt/MEDIAAPPS` on branch `lane/MEDIAAPPS`, from current main.
Read `COMMON.md`, CLAUDE.md, `G26-MEDIA-media-core.md` (a design study first, so the media transport may change; keep part A in-process), and `G17-APPS-port-apps.md` for
the app loop. **Don't touch** the media kit's transport, the servers, or the ALSA node
(G26). If the kit needs a fix, report it to G26 with file and line.

**On hold until G26's design is decided.** G26 is weighing per-codec worker
processes on unmodified `libavcodec` (the user's AOS design in
`~/Ailang-Self-Hosting-/MediaCenter/Codec/`) against Haiku's single ffmpeg plugin
below. If the worker design is chosen, this lane is rewritten around it. Don't
start part A until then.

## Order

**Part A: start now, in parallel with G26.** Decoding and encoding happen in the
app's own process (`BMediaFile`, `BMediaTrack`, the plugin manager loading from
`add-ons/media/plugins`), so they can be tested without the servers. If a call
needs media_server (for example `BMediaFormats` lookups), note it and stub
nothing. That test waits for G26.
1. **The ffmpeg plugin** (`src/haiku-upstream/src/add-ons/media/plugins/ffmpeg`).
   Select `BR2_PACKAGE_FFMPEG` (with avcodec, avformat, swscale and swresample)
   from the renku package, the way zlib is. Check which ffmpeg version buildroot
   ships against the API the plugin uses, and port the plugin to that version.
   Don't add a compatibility layer. Host build: pkg-config, skip with a message if
   it is missing.
2. **`raw_decoder` and `au_reader`.** Leave `ape_reader` out (it bundles its own
   decoder). List it as deferred.
3. **Plugin install path:** `/usr/lib/renku/add-ons/media/plugins/`. Check that
   the plugin manager looks there on the guest.

**Part B: after G26 lands (servers, mixer, ALSA output).**
4. **MediaPlayer:** plays a WAV and an Ogg/Vorbis or MP3 fixture with sound, and an
   MPEG-4 or WebM video fixture with picture and sound in sync. Use small committed
   fixtures, a few seconds each and a few hundred KB at most, with licenses you can
   ship (generate them with ffmpeg on the host).
5. **MediaConverter:** converts a WAV to Ogg (or another encoder ffmpeg provides).
6. **SoundRecorder:** records from the ALSA capture node. In QEMU the input is
   silence. The bar is a correctly formatted file of the right length.
7. **Cortex:** shows the node graph (mixer, ALSA, a running player).
8. **MidiPlayer and PatchBay:** need the MIDI kit (`kits/midi`, `kits/midi2`), the
   `midi_server` and a soft synth. Haiku's `BSoftSynth` uses FluidSynth and a
   SoundFont. Buildroot has fluidsynth but no SoundFont. Port the MIDI pieces, and
   play a MIDI fixture only if you can ship a small free SoundFont. Otherwise list
   it with what is missing.
9. **Not this lane:** TV and CodyCam (video capture; there is no V4L2 producer add-on
   and QEMU has no camera). List them.

Add each app to `src/renku/data/deskbar/categories` (Haiku's lists decide the
category).

## Tests

- GTest (host), part A: decode each fixture through `BMediaFile`/`BMediaTrack` and
  compare the frame count and a checksum of the first frames with what ffmpeg on
  the host reports; encode a WAV to Ogg and decode it back; the plugin manager lists
  the formats.
- QEMU guest (your own, headless, with its own SSH port and monitor socket; never
  the host desktop), part B: `scripts/renku-app-smoke.sh` for each app; MediaPlayer
  playing the video fixture (screendump) with sound in G26's wav capture;
  MediaConverter's output file decoded back; SoundRecorder's file format.

## Done when
- Part A: fixtures decode and encode on the host and the guest.
- Part B: the apps above play, convert and record, or are listed with their blocker
  and owner.
- ctest passes, `link_probe.sh` 0, `shim_audit.sh` 0 unregistered.
- The 7-item report from COMMON.md, plus the ffmpeg version and the plugin changes
  it needed, the packages added (image rebuild), fixture sources and licenses, and the
  smoke table.
