# Grok 37: desktop scanout on DRM/KMS (lane KMS)

Lane: `KMS`. Directories: `src/kanso/libs/hw/` (`DRMPick`, `DRMDevice`),
`src/kanso/servers/app_server/` (`LinuxKMSHWInterface`, `ScreenManager`),
their tests and `docs/plan/API_DIFFERENCES.md`.
Task ID: GFX-012.
Work in `~/kanso-wt/KMS` on branch `lane/KMS`, from current main.
Read `COMMON.md` (section 4b: the real PC is off limits) and CLAUDE.md,
"Display and input: app_server owns the glass".
Commit to `lane/KMS` only. Push nothing. Do not touch `lane/GL`, `lane/BROWSER`,
or the scroll-wheel edits.

**Start after G32 (lane HW) has landed.** HW owns `src/kanso/libs/hw/`
(`FramebufferPick`, `ConsoleGuard`) and has uncommitted changes to
`LinuxFBHWInterface`. Begin from a main that contains them, and put your new
code in new files (`DRMPick`, `DRMDevice`, `LinuxKMSHWInterface`) so the two
lanes do not edit the same lines.

G28 owns the GPU drivers, firmware, coldplug, and Mesa. This lane does not
edit the defconfig, the kernel, or the image packages. G9 owns the fbdev
interface; it stays compiled and becomes the fallback.

## Where things stand

app_server presents through `LinuxFBHWInterface` on `/dev/fb0`.
`ScreenManager::_ScanDrivers` always constructs that class.
`FBDevice` mmaps `/dev/fb0` and keeps a separate `B_RGB32` back buffer.
`_CopyBackToFront` memcpys the damaged rects into the mapping.
`SetMode` returns `B_NOT_SUPPORTED`. The comment in
`LinuxFBHWInterface::SetMode` says mode switches are GFX-012.
`WaitForRetrace` is `FBIO_WAITFORVSYNC`, which the DRM fbdev helper often
rejects.

Under that node the desktop is already DRM/KMS. G28 loads `amdgpu`,
`radeon`, `i915`, `nouveau`, `virtio-gpu`, and `bochs` as modules and keeps
`CONFIG_DRM_FBDEV_EMULATION`, so `/dev/fb0` is that driver's framebuffer
helper (`amdgpudrmfb`, `i915drmfb`, `nouveaudrmfb`, `bochs-drmdrmfb`), not a
second device. `FramebufferPick` already scores a DRM fbdev node at 100 and
`simpledrm` at 10. Coldplug runs before app_server, so the card node exists
when the desktop starts.

Checked on the Phenom QEMU guest (VGA, snapshot): `/dev/fb0` is
`bochs-drmdrmfb`, `/dev/dri/card0` exists, and both sysfs `device` links are
PCI `0000:00:03.0`. `libdrm.so.2` is on the image. `xf86drmMode.h` is in the
Buildroot sysroot. devtmpfs creates the node. There is no udev.

The cost on a real GPU is the helper. On Linux 6.6 the generic fbdev
emulation mmaps a shadow, and deferred I/O copies that shadow into the GEM
object the CRTC scans. Writing a dumb buffer and pointing the CRTC at it
skips that second copy. The userspace damage copy remains.

## What to build

1. **Open the card that already owns `fb0`.** `DRMPick` walks
   `/sys/class/drm/cardN` (not `cardN-*`, not `renderD*`). It opens
   `/dev/dri/cardN` whose `device` realpath equals
   `/sys/class/graphics/fb0/device`. If `fb0` is absent, it opens the first
   card with a connected connector. A `simpledrm` card loses when another
   card has a connected output. `KANSO_HW=fbdev` skips the picker and keeps
   today's interface. No udev, no device-manager daemon.

2. **Take the CRTC.** `ConsoleGuard` sets `KD_GRAPHICS` first, same as
   fbdev, so fbcon does not draw over the new buffer. Then `drmSetMaster`.
   Read the CRTC that is already driving the connected connector and keep
   that mode. Do not modeswitch during startup. One connector: that CRTC,
   otherwise the first connected connector.

3. **Scan out a dumb buffer.** `DRM_IOCTL_MODE_CREATE_DUMB`, format
   `DRM_FORMAT_XRGB8888` (little-endian `B_RGB32`, the layout `IsBgr32`
   already memcpys). `drmModeAddFB2` with that format named explicitly (not
   the legacy depth/bpp `drmModeAddFB`), mmap, clear, `drmModeSetCrtc`. Do not
   open `/dev/fb0` on this path. Link `libdrm` only, via `pkg_check_modules`,
   the same way app_server links freetype. Do not link `libdrm_amdgpu`,
   `libdrm_radeon`, `libdrm_nouveau`, GBM, or Mesa.

4. **Keep the drawing model.** `LinuxKMSHWInterface` is a `HWInterface`
   beside `LinuxFBHWInterface`. The back buffer stays `B_RGB32`.
   `_CopyBackToFront` memcpys the damaged rects into the dumb mapping.
   The software cursor still draws in `HWInterface::CopyBackToFront`, after
   that copy. The copy does not wait for vblank.
   **After every copy, call `drmModeDirtyFB` with the copied rects.**
   virtio-gpu, `udl` and other drivers without a scanout of system memory
   show nothing written to a dumb buffer until they are told it is dirty.
   amdgpu and bochs do not need it, so a bochs-only test would hide this.
   Treat `ENOSYS` (the driver needs no dirty call) as success, and remember
   it so the call is skipped from then on.
   `WaitForRetrace` is `DRM_IOCTL_WAIT_VBLANK` on that CRTC. Encode the CRTC
   by its index in `drmModeRes.crtcs`: index 1 is `DRM_VBLANK_SECONDARY`,
   index 2 and above go in the `DRM_VBLANK_HIGH_CRTC_SHIFT` bits
   (`drmCrtcGetSequence` does this for you where it exists). `RetraceSemaphore`
   stays `B_NOT_SUPPORTED` (nothing releases a semaphore on vblank).

5. **Fail for real.** If open, master, dumb create, addfb, or setcrtc fails,
   log the errno and construct `LinuxFBHWInterface`. Do not return `B_OK`
   for a CRTC that is not showing the dumb buffer. A failed KMS open must
   not leave the VT in graphics mode with nothing scanning out. Shutdown
   drops master, destroys the framebuffer and the dumb buffer, and restores
   `KD_TEXT`, so the fbdev helper takes the CRTC back on last close.
   **Restart.** Init restarts app_server after a crash. The kernel drops
   master when the dead process's fd closes; the new app_server must be able
   to take it again. That only works if no other process holds the primary
   node: app_server is the only process that opens `/dev/dri/cardN`; GL,
   Mesa and Iceweasel use `renderD*`. Check that on the guest (see Tests) and
   report any other holder of `cardN` you find.

6. **`ScreenManager::_ScanDrivers`** tries `LinuxKMSHWInterface` first and
   adds `LinuxFBHWInterface` only when KMS `Initialize` fails.

### After the desktop paints from the dumb buffer

Same class, same lane, second commit is fine:

- Two dumb buffers. The buffer that is not on the CRTC is one frame behind:
  it missed the damage of the frame now showing. Copy the union of this
  frame's damage and the previous frame's damage into it (keep the previous
  frame's region), or copy the whole buffer after a mode set. Copying only
  the new damage makes old content flicker back.
  Draw the software cursor into that buffer, then
  `drmModePageFlip(..., DRM_MODE_PAGE_FLIP_EVENT, ...)`.
- A flip completes later. Read the DRM fd and handle the flip-complete event
  (`drmHandleEvent`) before writing into the buffer that was just replaced;
  until then it may still be scanning out, and a second flip returns
  `EBUSY`. If a frame is ready while a flip is pending, merge its damage into
  the pending region and flip after the event; do not block the drawing
  thread on vblank.
  Override `CopyBackToFront` in the KMS class so the flip happens after the
  cursor draw. Call `drmModeDirtyFB` on the flipped buffer where the driver
  needs it. If the driver rejects page flip, keep writing the displayed
  buffer and log that error once.
- `GetModeList` returns the connector's modes. `SetMode` of a listed mode
  reallocates the dumb buffers and calls `drmModeSetCrtc`. Startup still
  uses the mode the CRTC already had.
- DPMS uses the connector's DPMS property. `SetBrightness` stays
  `B_NOT_SUPPORTED`.

## Files

| Piece | Place |
|---|---|
| Match `fb0` to `cardN` | `src/kanso/libs/hw/DRMPick.cpp` (+ header), same style as `FramebufferPick.cpp` |
| Master, dumb buffer, mmap, setcrtc, vblank, page flip, drop master | `src/kanso/libs/hw/DRMDevice.cpp` (+ header). Add both to the explicit `kanso_hw` source list |
| `HWInterface` subclass | `src/kanso/servers/app_server/LinuxKMSHWInterface.cpp` (+ header). The app_server `CMakeLists.txt` globs `*.cpp` |
| Which interface is created | `ScreenManager::_ScanDrivers` |
| One paragraph on the present path | `docs/plan/API_DIFFERENCES.md` |

Log one stderr line when KMS comes up: driver name, CRTC size, `kms`.
That line is what a serial console and the real-hardware check look for.

## Tests

- Host gtest, next to `HW_HardwareTest.cpp`, on a fake sysfs tree. The card
  whose `device` link matches `fb0` wins. `simpledrm` loses when another
  card is connected. `renderD128` is ignored. These tests do not open a DRM
  device and do not touch the host display.
- Existing `LinuxFBHWInterface` tests stay green. `KANSO_HW=fbdev` still
  maps `/dev/fb0`.
- Private headless QEMU only (own SSH port and monitor socket). Never the
  host desktop. Never `root@10.42.0.240`. Never `dd`. No image rebuild:
  `libdrm` and the DRM drivers are already in the image. Push the new
  app_server with `scripts/kanso-dev.sh`. Leave the mount guest on port
  2253 alone. The bochs guest already shows the shape this lane targets
  (`card0` and `fb0` on `0000:00:03.0`); use a second private port if that
  snapshot has to stay up.
- On that guest, after app_server starts: one fd is `/dev/dri/card0`, none
  is `/dev/fb0`, the stderr line says `kms`, a screendump shows the desktop,
  and quitting app_server restores the text console.
- **Restart:** `kill -9` app_server; after Init restarts it, the stderr line
  says `kms` again (master was taken again) and a screendump shows the
  desktop. While it runs, `ls -l /proc/*/fd | grep dri/card` shows only
  app_server; GL test programs hold `renderD128` only.
- **A second guest with `-device virtio-vga`** (not bochs). virtio-gpu needs
  `drmModeDirtyFB`; this is the run that proves damage reaches the screen.
  Move a window and screendump before and after: the new position shows and
  no stale copy is left behind.
- **After the page-flip commit:** on both guests, drag a window across a
  window that repaints often (a clock or Pulse). No old content reappears
  in the area the window left (the two-frame damage rule).
- `ctest` passes, `link_probe.sh` stays at the baseline, `shim_audit.sh`
  reports 0 unregistered. This lane adds no shim.

## Real hardware

The user's machine, not this lane's. Hand over the commands and what to
look for:

```
readlink /sys/class/graphics/fb0/device
readlink /sys/class/drm/card*/device
ls -l /proc/$(pidof app_server)/fd
cat /sys/class/drm/card*-HDMI-A-1/modes | head -1
```

The two `device` links match. app_server holds `/dev/dri/cardN` and does
not hold `/dev/fb0`. The log line names the driver. On the R9 290X that
driver is amdgpu on `card1` (not `card0`), and the mode is the one the TV
was already in: its preferred mode, 1366x768, the first line of `modes`.

## Out of scope

- Kernel bump, defconfig, firmware, coldplug, module options. fbdev
  emulation stays on. It is the fallback and how the card is identified.
- Mesa, GBM, EGL, and importing a `BGLView` or Iceweasel dma-buf.
  G28 still readbacks a finished GL frame into a `BBitmap`. Scanout of
  that buffer is a later follow-up on this task. app_server is the only
  process that calls `drmSetMaster`. GL keeps the render node.
- Iceweasel `KansoWindowBuffer`. The browser already delivers a shared
  `BBitmap`. Its own copies sit above this interface.
- A hardware cursor plane, and more than one monitor.
- Monitor hotplug (a TV turned off and on, a cable replugged, a second
  monitor). When it comes, it listens on the kernel's
  `NETLINK_KOBJECT_UEVENT` socket for DRM `HOTPLUG=1` events and rereads the
  connectors; there is no udev. Say in the report what happens today when
  the connected output goes away and comes back.
- An image rebuild.

## Done when

- With a DRM card present, app_server scans out a dumb buffer on that
  card's CRTC and does not open `/dev/fb0`.
- With no usable card, or with `KANSO_HW=fbdev`, the desktop still comes
  up on `LinuxFBHWInterface`.
- The QEMU proof above is done. The real-hardware commands are in the
  report.
- The 7-item report from COMMON.md, plus the errno that caused any
  fallback, and whether page flip was accepted or the displayed buffer
  is written directly.

## What this does to Speedometer

The kernel shadow blit goes away, and vblank starts working. Scrolling
and window repaints are the paints that get cheaper. The userspace damage
copy into the scanout buffer remains. Iceweasel's own copies remain. The
build is still plain x86-64 on a CPU without SSSE3, SSE4, or AVX. QEMU
bochs may feel similar to fbdev, because its mapping is already VRAM.
The shadow-blit cost is the real-GPU case.
