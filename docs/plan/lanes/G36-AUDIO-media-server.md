# Grok 36: sound that works on any PC: media_server, PipeWire, outputs, Media preferences (lane AUDIO)

Lane: `AUDIO`. This is G26's phase 2, rescoped for real hardware.
Directories: `src/kanso/servers/media/` (new: media_server with the add-on server
merged in), the presenter under `src/kanso/kits/media/` (new files where
possible), `src/kanso/preferences/media/` and `src/kanso/preferences/sounds/`
(new), the Deskbar volume replicant, `src/kanso/tools/kanso-audio-route.c`
(you absorb and then remove it), the audio rows in the defconfig and kernel
fragment, `scripts/kanso-stage.sh`, `src/kanso/init/Schema.ailang` (service rows
only), their tests and `docs/plan/API_DIFFERENCES.md`.
Task IDs: AUD-001 and up.
Work in `~/kanso-wt/AUDIO` on branch `lane/AUDIO`, from current main.
Read `COMMON.md` (section 4b: the real PC is off limits to lanes), CLAUDE.md,
`docs/plan/MEDIA_DESIGN.md` (all of it; "Decisions taken" is binding), and
`docs/plan/lanes/G26-MEDIA-media-core.md`. Commit to `lane/AUDIO` only; push nothing.

## Where things stand

- G26 phase 1 landed: the transport and ring (`ConnectionRing`, MEDIA-002),
  the mixer period (`MixPeriod`), the device clock (`DeviceClock`), playback
  workers, and `media_tone`, which plays a mixed period on ALSA (`AlsaPeriod`).
- There is **no media_server, no presenter service, no Media or Sounds
  preferences and no volume control** in the image. Kanso apps have no sound.
- Linux programs (Iceweasel, mpv) play straight to ALSA. Until now the default
  was card 0 device 0, the motherboard's analog out, even on a PC whose only
  speakers are an HDMI TV, and HDMI starts muted. `kanso-audio-route`
  (43c536d) is the stopgap: an Init service that reads jack sense and HDMI
  presence, writes `/etc/asound.conf` and unmutes the output. Read it and its
  test; its rule is the user's requirement.
- PipeWire is **not** in the image, although "Decisions taken" 1 and 2 make it
  the device backend and the desktop default.

## The user's requirement

Sound comes out of the right place with no setup. The user should not have to
think about it.
- **Every output is listed** with what is connected: analog jacks (codec jack
  sense: headphone, line out, speaker), HDMI and DisplayPort (connected, the
  display's name from its ELD, and whether it takes audio), USB audio, and
  Bluetooth later. Names a person understands ("SAMSUNG TV (HDMI)",
  "Headphones"), not `hw:1,11`.
- **Automatic choice**, the `kanso-audio-route` rule: a plugged-in analog
  output, else a connected display with audio, else the built-in analog. It
  follows plugging and unplugging while sound is playing (headphones in, sound
  moves; out, it moves back), for Kanso apps and Linux programs alike.
- **A manual choice overrides it** and is remembered per output, in the Media
  preferences. Unmute and a sane volume on first use.
- **Kanso apps and Linux programs share the device.** Iceweasel and
  `BSoundPlayer` can play at the same time.

## What to build

1. **PipeWire in the image** ("Decisions taken" 1 and 2): `pipewire`,
   `pipewire-alsa` (so ALSA programs such as Iceweasel go into the graph with
   no change to them), and a session policy. Write down the WirePlumber choice
   from MEDIA_DESIGN.md section 3: WirePlumber with its Lua policy, or Kanso's
   own small policy that implements the rule above (it is the
   `kanso-audio-route` decision, applied to PipeWire sinks). Pick one, measure
   image size and idle CPU, and say why. Sound must work with no logind, no
   D-Bus system bus, no systemd (SANDBOX_JAIL.md "No systemd"): Init starts the
   daemons. Check what PipeWire needs for that and report it.
2. **The presenter** on the PipeWire backend: one playback and one capture
   stream, the device position as the master clock (MEDIA-006). Exclusive ALSA
   stays its other backend for the QEMU wav test.
3. **media_server** with the add-on server merged (decision 7): the roster,
   the mixer, system sounds. Supervised by Init (service rows, restart
   policy 'always', after app_server).
4. **Outputs and routing**: one place that knows every output, its state and
   its human name, and moves the default when a jack changes. Kanso's media
   nodes and PipeWire's default sink follow the same choice.
5. **The Media preferences** (port upstream `src/preferences/media`): output
   and input lists, the automatic choice shown as such, a manual override, the
   mixer's controls. **The Sounds preferences** (system event sounds).
   **The Deskbar volume control** (Kanso's `desklink` volume replicant; the
   first-login script already adds it when `/usr/bin/media_server` exists).
6. **Remove `kanso-audio-route`** once this does its job: delete the program,
   its test, its staging row and its Init service in the same commit, and
   leave `/etc/asound.conf` to `pipewire-alsa`.

## Rules

- Plain x86-64 baseline (no SSE4/AVX); the test PC is a Phenom II.
- Never touch the host desktop's sound (no PipeWire or PulseAudio on the host,
  no `aplay` on the host's devices). Never install host packages.
- No shoehorning (CLAUDE.md): no fake hmulti device, no Kanso port numbers in
  PipeWire.

## Tests

- Host GTest: the routing rule on captured jack and ELD states (reuse
  `audio_route_test.sh`'s fixtures, including the test PC's), the override and
  its persistence, hotplug order.
- QEMU guest (own SSH port and monitor socket), headless with
  `-audiodev wav`: a 440 Hz tone through media_server's mixer lands in the wav
  (frequency checked); `BSoundPlayer` and an ALSA program (`aplay` or a test
  program, through `pipewire-alsa`) at the same time, both in the wav; the
  Media preferences window opens (screendump); unplug/plug emulation (an HDA
  device added and removed with `device_add`/`device_del`) moves the default.
- The real PC (COMMON.md 4b): put the commands in your report. It has an
  ALC889 (card 0, every jack empty) and an R9 290X whose HDMI pcm 11 is a
  Samsung TV. What to check there: YouTube in Iceweasel plays on the TV;
  headphones in the front jack take over; the Deskbar volume works.

## Done when

- The QEMU tests above pass, with screendumps and the wav check.
- `MEDIA_DESIGN.md` updated with the policy choice and the measurements.
- `kanso-audio-route` removed.
- ctest passes, `link_probe.sh` 0, `shim_audit.sh` 0 unregistered.
- The 7-item report from COMMON.md, with the commands for the PC check.
