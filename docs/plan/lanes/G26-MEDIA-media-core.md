# Grok 26: media kit, media servers and sound output (lane MEDIA)

Lane: `MEDIA`. Directories: `src/renku/kits/media/`, new
`src/renku/servers/media/` and `src/renku/servers/media_addon/`, new
`src/renku/add-ons/media/media-add-ons/` (mixer, the ALSA node), new
`src/renku/preferences/media/` and `preferences/sounds/`, the media service rows in
`src/renku/init/`, the kernel fragment
(`config/buildroot/board/renku/qemu-x86_64/linux.fragment`), the defconfig and
`config/buildroot/package/renku/` (alsa-lib only), `run-qemu.sh` (audio options),
`scripts/renku-stage.sh` (media layout), their tests, `docs/plan/IPC_TRANSPORT.md`
(the media section) and `docs/plan/API_DIFFERENCES.md`. Task IDs: MEDIA-001 and up
(IPC-009 is the transport part).
Work in `~/renku-wt/MEDIA` on branch `lane/MEDIA`, from current main.
Read `COMMON.md`, CLAUDE.md ("No shoehorning", dev loop, Linux syscall strategy) and
**all of** `docs/plan/IPC_TRANSPORT.md`, especially sections 5 and 6 and the note
that the media kit uses `SendToPort` and memfds (IPC-009).
G27 (codecs and media apps) starts on codecs in parallel and needs your servers for
playback. G28 (GL) and G29 (Mail) also touch the defconfig. Keep your rows together
and expect small merges.

## The problem

The media kit compiles (`4c3ecb4`, 61/61 files) and nothing runs. There is no
`media_server` or `media_addon_server`, no sound in the kernel config (no
`CONFIG_SND`), no ALSA in the image, no audio device in QEMU, and no media add-ons.
ActivityMonitor links the media kit and only reads from it.

The hard part is the transport, not the code:
- The media kit talks to nodes by writing to their control ports
  (`DataExchange.cpp`, `SendToPort`/`QueryPort`, `PortPool`). Those ports belong
  to other processes. On Renku, `write_port` to another process's port_id returns
  `B_BAD_PORT_ID`. A `port_id` only works across processes together with its team
  (`IPC_TRANSPORT.md` section 1 and section 6).
- Buffers are areas shared by `area_id` (`BufferCache`, `SharedBufferList`,
  `BBufferGroup`, `media_server`'s `BufferManager`). On Renku,
  `clone_area(foreign id)` is `B_BAD_VALUE`. Memory crosses processes as a memfd
  over a socket, and the receiver calls `renku_area_import`.

## What to build

1. **Transport (IPC-009).** Find every cross-process port write and area clone in
   the media kit and servers (`grep write_port\|clone_area\|SendToPort` gives about
   27 sites in the kit). Route each through the existing team-aware transport:
   `SendToPort(team, port, ...)` in `librenku/port/Port.h`, with the team taken from
   where the kit already has it (`media_node`, `live_node_info`, the server's node
   table). Where the kit has only a port, find where the team is known and carry
   it. Don't add a global port namespace. Shared buffers travel as memfds; the
   media_server hands them out. Write the design into the media section of
   `IPC_TRANSPORT.md` **before** coding the rest, and say so in your first WIP
   commit so the review can look at it early.
2. **Servers.** Port `media_server` and `media_addon_server` from
   `src/haiku-upstream/src/servers/media{,_addon}`. AOS Init starts them with the
   desktop session and restarts them if they die (same as Deskbar, `3f059bd`).
   A node in a client that dies is cleaned up by watching its pidfd, the way the
   registrar's `TeamWatch` does. Don't poll.
3. **Sound in the kernel and QEMU.** Add `CONFIG_SND`, `CONFIG_SND_HDA_INTEL` and
   the HDA generic codec to the kernel fragment. Add `BR2_PACKAGE_ALSA_LIB` to the
   renku package (Config.in select + `RENKU_DEPENDENCIES`, like zlib).
   `run-qemu.sh` gets `-device intel-hda -device hda-duplex`, with
   `-audiodev wav,path=<file>` for `--headless` (tests read the file) and
   `-audiodev none` by default for the window. An `--audio` option uses the host's
   default backend. This needs an image rebuild. List the packages and options
   in the report.
4. **The ALSA node.** A new media add-on (`media-add-ons/alsa`) that publishes each
   ALSA PCM playback and capture device as a `BBufferConsumer`/`BBufferProducer`
   with its own `BTimeSource`, timed from the ALSA hardware pointer. It replaces
   Haiku's `multi_audio` (which talks to Haiku's hmulti driver). Don't fake an
   hmulti device. Use alsa-lib, mmap or read/write, in a realtime thread. Underruns
   are recovered and counted, not hidden.
5. **Mixer.** Port `media-add-ons/mixer`. Default output is the ALSA node. Volume
   and mute work.
6. **Preferences.** Media (`preferences/media`: choose the in/out device and show the
   mixer) and Sounds (`preferences/sounds`: system event sounds). Also the Deskbar
   volume control (`desklink`'s VolumeControl replicant; it needs G22's replicant
   loading, so test it once G22 lands or report that it is waiting).
7. **A tone you can hear.** `media-add-ons/tone_producer_demo` (or a small test
   program) connected to the mixer plays a 440 Hz tone. In headless QEMU it shows up
   in the wav file.

## Tests

- GTest (host):
  - The transport: two processes, one publishes a node with a control port, the
    other sends it a request and gets the reply. A buffer group created in one
    process is readable and writable from the other (memfd), and freed when either
    side dies.
  - media_server node registration, roster queries (`GetDormantNodes`,
    `GetLiveNodes`, `Connect`, `Disconnect`), and cleanup when a client process is
    killed.
  - The ALSA node against ALSA's `null` plugin or a `file` PCM (no hardware): format
    negotiation, buffer flow, time source advancing.
- QEMU guest (your own, headless, with its own SSH port and monitor socket; never
  the host desktop):
  1. media_server and media_addon_server running after boot; `ps` output.
  2. The tone: the wav file has a 440 Hz peak. Check with a small FFT or
     zero-crossing script in the test.
  3. The Media preference showing the ALSA output and the mixer (screendump).
  4. Killing a client that owns a node leaves media_server healthy.

## Done when
- A tone plays through mixer → ALSA in QEMU; servers are supervised; the transport
  design is written down and tested.
- ctest passes, `link_probe.sh` 0, `shim_audit.sh` 0 unregistered.
- The 7-item report from COMMON.md, plus the IPC design summary, the packages and
  kernel options added, the measured latency (buffer size and period) on QEMU, and
  the list of media kit calls that still return an error with the reason.
