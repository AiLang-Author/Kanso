# Grok 26: media on Kanso, design study first (lane MEDIA)

Lane: `MEDIA`. Task IDs: MEDIA-001 and up (IPC-009 is the transport part).
Work in `~/kanso-wt/MEDIA` on branch `lane/MEDIA`, from current main.
Read `COMMON.md`, CLAUDE.md ("No shoehorning", Linux syscall strategy, "app_server
owns the glass") and **all of** `docs/plan/IPC_TRANSPORT.md`.

**This lane has two phases.**
- **Phase 1** is a design study. Its result is a document, plus prototype code with
  measurements.
- **Stop at the end of phase 1 and report.** The user and the reviewer will discuss
  the options and pick one.
- **Phase 2** (implementation) starts only after that, with the decisions written
  into the design document.

Don't port the servers or the add-ons in phase 1.

## Where things stand

- The media kit compiles (`4c3ecb4`, 61/61 files) and nothing runs.
- There is no `media_server`, no `media_addon_server` and no media add-on.
- The kernel has no sound (`CONFIG_SND` is off).
- There is no ALSA in the image and no audio device in QEMU.
- G27 (codecs and media apps) is decoding in-process in parallel. Its playback
  waits for this lane.

How Kanso's media kit works, and why it doesn't fit Kanso as-is (check each point in
the source):
- **Control.** Every node has a control port. Clients and other nodes write to it
  directly (`DataExchange.cpp`, `PortPool`, `MediaRoster.cpp`).
  `media_source`/`media_destination` carry a `port_id`
  (`MediaDefs.h`: "must be the same as media_node.port for owner"). On Kanso a
  `port_id` is process-local. `write_port` to another process's port returns
  `B_BAD_PORT_ID`. Across processes a port means something only as the pair
  `(team, port)` (`IPC_TRANSPORT.md`, sections 1 and 6).
- **Buffers.** Buffers live in areas shared by `area_id` (`BufferCache`,
  `SharedBufferList`, `BBufferGroup`, media_server's `BufferManager`). A producer
  tells a consumer about each buffer with a port message (`BUFFER_RECEIVED`). On
  Kanso `clone_area` of another process's area is `B_BAD_VALUE`. Memory crosses as
  a memfd over a socket (`kanso_area_import`).
- **Time.** `BTimeSource` publishes its time to all clients through a shared area
  (`TimeSource.cpp`, `TimeSourceTransmit`). Same area problem.
- **Realtime.** Nodes run at `B_REAL_TIME_PRIORITY`, with locked memory
  (`RealtimeAlloc.cpp`).
- **Hardware.** Kanso's `multi_audio` add-on talks to Kanso's hmulti driver. Kanso
  has ALSA. We won't fake an hmulti device.

## Phase 1: the design study

Write `docs/plan/MEDIA_DESIGN.md`. For each question below:
- describe each option concretely: which files change and how big the change is;
- give the cost in latency, CPU, complexity and risk;
- say how it fits CLAUDE.md;
- give your recommendation and why.

Back the numbers with small prototypes, not estimates. Keep the prototypes in
`src/kanso/tools/media-proto/` or on the branch only; they don't need to merge.

1. **Control messages across processes.**
   - (a) Carry the team with every port. Add the team to `media_node`,
     `media_source`, `media_destination` and `live_node_info`, and send with
     `SendToPort(team, port, ...)`. All add-ons and apps rebuild, which is fine
     (no binary compatibility).
   - (b) Media-scoped global IDs. media_server hands out IDs that map to
     `(team, port)`, and the kit resolves and caches them. That is a small global
     namespace, but only inside the media kit. Does it break the "no global port
     namespace" rule, or is it acceptable when it's private to media?
   - (c) media_server relays all control messages. It already knows every node.
   - Any other option you find.
2. **The buffer data path.**
   - (a) Kanso's model: shared buffers as memfds handed out by media_server, and a
     `BUFFER_RECEIVED` message per buffer over the cross-process transport.
   - (b) A shared-memory ring per connection between producer and consumer
     (memfd), signalled with an eventfd or futex. Control messages stay on ports.
   - Prototype both. Measure a 48 kHz stereo float stream with 256-frame and
     1024-frame buffers between two processes: the latency, the jitter histogram
     (p50/p99/max over at least 60 s) and the CPU, idle and under load (a parallel
     build). Run on the host and in QEMU.
3. **Who mixes, and who owns the sound device.**
   - (a) The Kanso stack is the only audio stack. The mixer node plus an ALSA node
     open the `hw:` device exclusively, the way app_server owns the frame buffer.
     Linux programs that use ALSA directly then can't play at the same time.
   - (b) The ALSA node uses ALSA's `dmix`/`plug`, so others can share the device.
     This adds latency.
   - (c) PipeWire (or JACK) underneath: the media kit's output node is a PipeWire
     client. You get coexistence with Linux apps, Bluetooth audio and device
     switching, but a large daemon and a second graph under Kanso's node graph.
   - (d) Kanso's media nodes on top of PipeWire's graph directly, as a deeper
     integration. Is it feasible?

   For each one: what it costs in the image (size, packages, services), what it
   means for latency, and what it means for future Linux apps on Kanso.

   **The user's current leaning, to weigh seriously, not to rubber-stamp:**
   - Put the media nodes on the PipeWire path (d).
   - Make one hardware clock, the audio device's crystal, the master time base for
     everything: audio, video presentation, and the time sources in question 4.
   - Feed it either through PipeWire or straight to ALSA.

   A PipeWire port matters for third-party Linux software: DAWs, video editors
   (NLEs), and anything that speaks PipeWire or JACK. That leaning comes with
   breaking ffmpeg into its parts: demux, decode and resample as separate stages
   that sit as nodes in the graph, instead of the monolithic ffmpeg plugin G27
   ports.

   The user has built this in AOS. Read it and treat it as a primary candidate,
   not background:
   - **`~/Ailang-Self-Hosting-/MediaCenter/Codec/`.** One small worker process per
     codec (`mp3_worker.c`, `aac_worker.c`, `opus_worker.c`, `flac_worker.c`,
     `vorbis_worker.c`, `pcm_worker.c`, `h264_worker.c`, `h265_worker.c`,
     `vp9_worker.c`, `av1_worker.c`, about 260 lines each). Each links upstream
     `libavcodec` unmodified and wraps exactly one decoder. ffmpeg's own pipeline
     (the wrapper) is gone, and the codecs stay upstream code, so updates stay
     cheap. `demux_worker.c` turns a file into packet rings.
   - **`ailang_codec_abi.h`.** The worker ABI. A packet ring in, a frame ring out,
     both shared-memory rings. Every record carries `pts_ns`, absolute
     nanoseconds on the media clock, so clock sync attaches at each codec.
   - **`~/Ailang-Self-Hosting-/Librarys/Media/Library.MediaClock.ailang`.** One
     authoritative clock, derived from ALSA's `samples_out` (the audio crystal).
     `CLOCK_MONOTONIC_RAW` is only used to measure drift.
   - **`Library.NodeGraph.ailang`.** Nodes are processes joined by rings: source,
     decoder, mixer, presenter. Presenters tick on each ALSA period.
   - **`Library.CodecRing.ailang`, `Library.MixerNode.ailang`, the `Demux*`
     libraries.**

   Questions for this candidate:
   - How do Kanso's nodes, `BMediaRoster` connections, `BBufferGroup` and
     `BTimeSource` map onto worker processes, rings and the crystal clock?
   - Do `BMediaFile`/`BMediaTrack` become thin clients of a codec worker, or do
     the workers load in-process?
   - Where does PipeWire sit: as a presenter or sink alongside ALSA, or under
     both?
   - On Kanso the rings are memfds handed over a socket, not `/dev/shm` names
     (CLAUDE.md). Say what changes.
   - Ring indices shared between processes need atomics or a futex doorbell.
     Check the ABI's.

   Measure this path in the prototypes next to (a) and (b) of question 2.

   Lay out what (d) with one master clock means in practice:
   - how Kanso's `BTimeSource` and node latencies map onto PipeWire's graph clock
     and quantum;
   - what a Kanso node looks like as a PipeWire node (in-process filter, or a
     client per node);
   - whether `BMediaRoster` connections map onto PipeWire links;
   - what a split-up ffmpeg means for G27;
   - what "PipeWire or ALSA directly" means: one design with two back ends, or two
     designs.

   Compare this honestly with (a).
4. **Time sources.** A memfd-shared `TimeSourceTransmit`, versus a time source
   driven by the ALSA hardware pointer, versus `CLOCK_MONOTONIC` plus drift
   correction. How does each map to `BTimeSource` semantics (`PerformanceTimeFor`,
   `RealTimeFor`, drift)?
5. **Realtime scheduling.** How `B_REAL_TIME_PRIORITY` maps to Linux: SCHED_FIFO or
   SCHED_RR with `RLIMIT_RTPRIO`, rtkit, or no realtime. Who grants it under AOS
   Init. `mlock` limits for `RealtimeAlloc`. What happens to a node that misses a
   deadline.
6. **Process model.** Keep `media_server` and `media_addon_server` as two processes
   like Kanso, or merge them? Where does the device-owning node run? How is a dead
   client's node cleaned up (pidfd, as the registrar's `TeamWatch` does)?
7. **What else needs the same answer.** The MIDI kit (`midi_server`), the game kit's
   sound (`BGameSound`, `BPushGameSound`) and `BSoundPlayer`. Check whether they
   use the same paths.

End the document with a recommended combination. Also add a short list of the
questions you think the user must decide, with each one's trade-off in one line.

**Phase 1 report:** the document, the prototype numbers (tables), and the list of
decisions needed. Don't change any code outside the prototypes. Then stop.

## Phase 2 (after the decisions; outline, refined in the design doc)

- The transport and buffer path as decided (IPC-009), with tests: two processes
  exchange control requests and buffers, and a dying side is cleaned up.
- `media_server` and `media_addon_server`, supervised by AOS Init with the desktop
  session.
- Sound in the kernel and QEMU:
  - `CONFIG_SND`, `CONFIG_SND_HDA_INTEL` and the HDA generic codec in the
    kernel fragment;
  - `BR2_PACKAGE_ALSA_LIB` (or what the decision needs) in the kanso package;
  - `run-qemu.sh` with `-device intel-hda -device hda-duplex`,
    `-audiodev wav,path=...` for headless, `none` by default for the window, and
    an `--audio` option.
- The ALSA node (or the decided output), the mixer, the Media and Sounds
  preferences, and the Deskbar volume control (needs G22).
- Acceptance: in headless QEMU a 440 Hz tone goes through the mixer to the output
  and lands in the wav file. A test checks the frequency.
  Then: ctest passes, `link_probe.sh` is 0, `shim_audit.sh` has 0 unregistered,
  and the 7-item report from COMMON.md.
