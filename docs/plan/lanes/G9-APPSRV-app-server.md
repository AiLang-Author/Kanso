# Grok 9: app_server on Linux fbdev (lane APPSRV)

Lane: `APPSRV`. Directory: `src/renku/servers/app_server/`.
Task IDs: GFX-004 (`LinuxFBHWInterface`), GFX-008 (input into app_server),
GFX-011 (delete Haiku HW backends), GFX-013 (delete overlays), GFX-005, GFX-006.
Read `COMMON.md` (including section 5b), CLAUDE.md "Display and input",
`docs/plan/IPC_TRANSPORT.md`, `docs/plan/SYSCALL_AUDIT.md`.

Upstream: `src/haiku-upstream/src/servers/app/` (96 files, 60k lines).
Already in the tree: `src/renku/libs/agg/` (Anti-Grain Geometry),
`src/renku/libs/hw/` (`FBDevice`, `InputManager`, tested).

## Work

1. **Compile** app_server as `renku_app_server` (static) per COMMON 5b.
   FreeType from the system (`pkg-config freetype2`); add `BR2_PACKAGE_FREETYPE`
   to the renku package selects in `config/buildroot/package/renku/Config.in`.
2. **Delete the Haiku hardware backends** (GFX-011/013):
   `drawing/interface/local/` (accelerant drivers), `remote/`, `virtual/`,
   overlay support. Not ported, not stubbed: deleted.
3. **`LinuxFBHWInterface`** (GFX-004): a `HWInterface` subclass on
   `renku_hw::FBDevice`. Front buffer = the mapped framebuffer, back buffer =
   FBDevice's back buffer, `CopyBackToFront`/`_CopyBackToFront` = `FBDevice::Flush`
   with the damaged rects. Mode list = the current mode only (fbdev can't switch
   modes reliably; KMS is GFX-012). `RetraceSemaphore`/`WaitForRetrace` via
   `FBDevice::WaitVSync` or not supported (real error). DPMS/brightness:
   `B_NOT_SUPPORTED`. Cursor: software cursor via HWInterface's existing path.
   `ScreenManager` creates this interface (GFX-004 acceptance).
4. **Console**: app_server owns the VT via `renku_hw::ConsoleGuard` (keyboard
   off, KD_GRAPHICS, restore on any exit). Already tested; just use it.
5. **Input** (GFX-008 now, IPC-011 next): start with app_server reading
   `renku_hw::InputManager` directly through an `EventStream` subclass, so the
   desktop is usable before input_server is wired. Then implement the receiving
   side of `docs/plan/INPUT_PROTOCOL.md` (written by lane SRV/G7) as a second
   `EventStream`, and make it the default once input_server works.
6. **Delete with callers**: `_kern_frame_buffer_update`, `ktrace_printf`,
   `debug_thread`; `get_cpuid` goes through L1. `suspend_thread` calls lived in
   the remote backend, which is deleted.
7. **Client connections**: app_server publishes the `app_server` service
   (IPC_TRANSPORT section 4). ServerLink over sockets is phase C of L6; until
   then app_server's side of the link can't be tested end to end. Build what
   compiles, and note the dependency in your report.
8. **Fonts**: app_server's font manager scans font directories. Use
   `/usr/share/fonts` (DejaVu/Noto in the image: add `BR2_PACKAGE_DEJAVU`) plus
   the paths in `docs/plan/FILESYSTEM_LAYOUT.md`.

## Acceptance
- `renku_app_server` builds; Haiku HW backends and overlays deleted; probe symbols
  owned; shim audit clean.
- Tests: `LinuxFBHWInterface` against a fake FBDevice (memory buffer): drawing
  a rect into the back buffer and `CopyBackToFront` lands the right pixels in the
  front buffer for 32/24/16 bpp; the InputManager `EventStream` delivers
  key and mouse events.
- A test program `app_server_fbsmoke` (built only with `RENKU_LINK_PROGRAMS`)
  that draws a filled rect and a line of text through app_server's drawing engine
  into the real framebuffer. Claude runs it in the QEMU guest.
