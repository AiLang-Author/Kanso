# Grok 27: codecs, video playback and media apps (lane MEDIAAPPS)

Lane: `MEDIAAPPS`. Directories: new `src/renku/add-ons/media/plugins/` (a small
ffmpeg add-on, `raw_decoder`, `au_reader`), new `src/renku/servers/media/codec_worker/`
(or the path G26 uses for media binaries; follow it), the new decoder node in
`src/renku/kits/media/` (new files only, see below), new app directories for the
apps below, the defconfig and `config/buildroot/package/renku/` (ffmpeg only),
`scripts/renku-stage.sh`, `src/renku/data/deskbar/categories`, their tests and
`docs/plan/API_DIFFERENCES.md`.
Task IDs: MEDIA-020 and up.
Work in `~/renku-wt/MEDIAAPPS` on branch `lane/MEDIAAPPS`, from current main.
Read `COMMON.md`, CLAUDE.md, `docs/plan/MEDIA_DESIGN.md` ("Decisions taken" and
"Recommended combination" are binding), and `G17-APPS-port-apps.md` for the app
loop.

**Don't touch** G26's code: the media kit's transport (`ConnectionRing`,
`DataExchange`, `MediaRoster`, `MediaNode`), media_server, the presenter, the
mixer, ALSA/PipeWire. If you need a change there, report it to G26 with file and
line. G26 and G28/G29 also edit the defconfig. Keep your rows together.

## What G26 decided, and what it means here

From `MEDIA_DESIGN.md`:
- **Playback is workers.** Demux worker (libavformat) → packet ring → one codec
  worker (libavcodec, one decoder) → frame ring → mixer ring → presenter. The
  worker resamples to the device rate (libswresample) itself; the device rate is
  an argument, and a rate change restarts the worker.
- **`BMediaFile` / `BMediaTrack` stay in-process.** They load a decoder add-on in
  the caller's team and call the same libavcodec. MediaConverter, thumbnails and
  checksum tests are function calls, not workers. They return the file's native
  format unless the caller asks for another.
- **ffmpeg is split up, per the AOS design** (`~/Ailang-Self-Hosting-/MediaCenter/Codec/`).
  There is no "ffmpeg plugin" and no ffmpeg pipeline. The pieces are separate and
  each links only the upstream library it needs, unmodified:
  - **demux**: libavformat, file → packets;
  - **decode**: libavcodec, exactly one decoder per unit (mp3, aac, vorbis, opus,
    flac, pcm, h264, hevc, vp9, av1: whatever buildroot's ffmpeg has);
  - **resample**: libswresample, only where a rate or layout changes;
  - **scale**: libswscale, only for video pixel formats.
  Codec updates stay upstream. Don't port Haiku's 9,000-line ffmpeg plugin, and
  don't write one add-on that wraps all of ffmpeg.
- The plugin ABI stays for `raw_decoder`, `au_reader` and any non-ffmpeg add-on.
- Video playback threads stay `SCHED_OTHER`. No realtime here.

## Order

### Part A: start now (needs nothing from G26)

1. **The ffmpeg libraries in the image, not the ffmpeg tools.** Select
   `BR2_PACKAGE_FFMPEG` with avcodec, avformat, swscale and swresample, and turn
   off the `ffmpeg`/`ffprobe` programs and anything else that is the ffmpeg
   pipeline rather than a library (avfilter, avdevice, postproc) unless a piece
   below needs it; say which. Report buildroot's ffmpeg version and the image
   size delta. Image rebuild needed. Host build: pkg-config, skip with a message
   if missing.
2. **The split pieces as media add-ons** under `add-ons/media/plugins/`, so
   `BMediaFile`/`BMediaTrack` use them in-process through the plugin ABI:
   - one **`Reader`** add-on on libavformat (the demux piece);
   - one **`Decoder`** add-on per codec, each opening exactly one libavcodec
     decoder. They share one small loop (in the common library below), so each
     codec is a few lines of registration, not a copy of the loop;
   - one **`Encoder`** add-on per encoder MediaConverter needs (Vorbis, or
     another one buildroot's ffmpeg has);
   - resample and scale as separate helpers, called only when the caller asks
     for a format other than the file's.
   Write them fresh against the current ffmpeg API. Use upstream's plugin as the
   spec for format mapping (`media_format` ↔ codec ids, `media_codec_info`), not
   as code to port. One small common library holds the codec-id/format mapping
   and the decode loop; part B's worker links the same library, so there is one
   mapping and one loop. Target for all of it: under 1,500 lines. Past 2,500,
   stop and report.
3. **`raw_decoder` and `au_reader`**: port from upstream. `ape_reader` is deferred
   (it bundles its own decoder).
4. **Plugin install path** `/usr/lib/renku/add-ons/media/plugins/`. Check that
   `PluginManager` loads from there on the guest.
5. **MediaConverter**: port it. Converting is in-process, so it doesn't wait for
   G26.
6. **Fixtures**: small committed files, a few seconds and a few hundred KB each,
   generated with ffmpeg on the host from synthetic sources (tones, `testsrc`),
   so licensing is yours: WAV, Ogg/Vorbis or MP3, and an MPEG-4 (H.264 + AAC) or
   WebM (VP9 + Opus) clip with a visible frame counter and an audio click on each
   second, for sync checks.

### Part B: after G26 is merged into main

Rebase onto main first, then:

7. **The codec workers.** The same split as processes: a demux process, one
   decode process per stream (exactly one decoder each), resample inside the
   audio decode process at the device rate (G26 decision 5). One executable
   (`renku-codec-worker`), role and codec on argv (`demux <file>`,
   `decode <codec> --rate <hz>`), so it is one process per codec without ten
   copies of the same loop (G26 decision; the AOS design has a binary per codec).
   The AOS workers in `~/Ailang-Self-Hosting-/MediaCenter/Codec/` are the design
   reference (about 260 lines each); keep the same shape but use G26's rings, not
   the AOS `/dev/shm` names or its 1 ms poll. Rings arrive as memfds, wake-ups on
   eventfd, `pts_ns` stream-relative (MEDIA_DESIGN.md "The AOS candidate").
   Audio comes out at the device rate. Video frames go into memfd buffers passed
   by reference.
8. **The decoder node** (new files in `kits/media/`): a `BMediaNode` that
   `posix_spawn`s the demux and decode workers, passes the memfds, holds their
   pidfds, and turns a worker crash into an error on the node, not a hang. Workers
   are not Init services.
9. **MediaPlayer.** Port it. Keep its UI, playlist and `PlaybackManager`. The seam
   is `supplier/`: add a worker-backed `TrackSupplier` beside
   `MediaFileTrackSupplier` and use it for playback. Keep `MediaFileTrackSupplier`
   for file info and as the fallback if a worker can't start. Audio goes through
   the mixer; video frame timing compares `pts_ns` with G26's time source (device
   position), not a sleep on MediaPlayer's own clock. Show the video in
   `VideoView` through `BBitmap` (no overlays). Report any MediaPlayer change
   outside `supplier/` with the reason.
10. **SoundRecorder**: records from the capture side of G26's presenter. In QEMU
    the input is silence; the bar is a correctly formatted file of the right length.
11. **Cortex**: shows the Haiku roster's node graph (mixer, presenter, a running
    player).

### Not this lane (list them, with what is missing)

- MidiPlayer and PatchBay: the MIDI kits, `midi_server`, FluidSynth and a
  SoundFont. A later lane.
- TV and CodyCam: video capture (no V4L2 producer, no camera in QEMU).
- `ape_reader`.

Add each app to `src/renku/data/deskbar/categories` (Haiku's lists decide the
category).

## Tests

- GTest (host), part A: decode each fixture through `BMediaFile`/`BMediaTrack` and
  compare frame count and a checksum of the first frames with what ffmpeg on the
  host reports; encode a WAV to Ogg and decode it back; the plugin manager lists the
  formats; the format mapping round-trips.
- GTest (host), part B: the worker decodes a fixture into a ring and its output
  matches the in-process decoder (same frames; audio within the resampler's
  tolerance); killing a worker mid-stream makes the decoder node report an error
  and reap it through the pidfd, with no zombie and no hang.
- QEMU guest (your own, headless, with its own SSH port and monitor socket; never
  the host desktop):
  - `scripts/renku-app-smoke.sh` for each app;
  - MediaPlayer plays the WAV and Ogg/MP3 fixtures, and the video fixture with a
    screendump showing the frame counter, sound in G26's wav capture, and A/V
    offset measured from the counter against the clicks (report the number;
    within 45 ms is the bar);
  - MediaConverter's output decoded back; SoundRecorder's file format.

## Done when

- Part A: fixtures decode and encode on the host and the guest; MediaConverter works.
- Part B: MediaPlayer plays audio and video in sync through workers; SoundRecorder
  and Cortex work, or are listed with their blocker and owner.
- ctest passes, `link_probe.sh` 0, `shim_audit.sh` 0 unregistered.
- The 7-item report from COMMON.md, plus the ffmpeg version, the add-on's and the
  worker's line counts, the packages added (image size delta), fixture sources, the
  A/V offset, the screendumps and the smoke table.
