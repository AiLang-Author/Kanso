# Grok 38: the Screen preferences on DRM/KMS (lane SCREEN)

Lane: `SCREEN`. Task IDs: GFX-013 and up.
Directories: `src/kanso/servers/app_server/LinuxKMSHWInterface.*` and the
app_server screen-configuration code it needs (`ScreenManager`,
`ScreenConfigurations`, `DesktopSettings`, `Workspace` where it stores modes),
`src/kanso/libs/hw/DRMDevice.*`, `src/kanso/preferences/screen/` (only where
it assumes something KMS cannot do), their tests and
`docs/plan/API_DIFFERENCES.md`.
Work in `~/kanso-wt/SCREEN` on branch `lane/SCREEN`, from current main
(`26ac25f` or later, which has G37's KMS scanout).
Read `COMMON.md` (section 4b: the real PC is off limits), CLAUDE.md
("Display and input"), and `docs/plan/lanes/G37-KMS-drm.md`.
Commit to `lane/SCREEN` only. Push nothing.

## Goal

The Screen preferences work on a KMS desktop the way they do on Kanso: the
list shows the modes the monitor offers, by resolution and refresh rate;
picking one switches the screen, asks "keep these settings?" and reverts by
itself if nobody answers; the choice is saved and comes back at the next
boot; the monitor's name shows in the panel.

## Where things stand (checked on main 26ac25f)

`LinuxKMSHWInterface` already has `GetModeList` (the connector's modes),
`GetPreferredMode` (the EDID preferred mode), and `SetMode` (modeset, new
dumb buffers, falls back to the previous mode if the buffers cannot be
allocated). Startup keeps the mode the CRTC already had. Gaps:

1. **`SetMode` matches a mode by width, height and pixel clock only.**
   Interlaced and progressive modes can share all three (1920x1080 at
   74.25 MHz is both 1080i60 and 1080p30). Match on the full timing: total
   sizes, sync positions and flags (`B_TIMING_INTERLACED`, sync polarity),
   and fill those flags in `FillTiming` from `DRM_MODE_FLAG_*`.
2. **`ProposeMode` ignores the candidate** and returns the current mode.
   Implement it the way Kanso's accelerants do: find the connector mode that
   fits the candidate within `low`/`high`, return `B_OK` with that mode, or
   `B_BAD_VALUE`/`B_ERROR` as upstream does. `GetPixelClockLimits` and
   `GetTimingConstraints` return real limits from the connector's mode list
   (or a documented "list only" answer the Screen panel accepts).
3. **The choice is not remembered.** Find where Kanso's app_server stores a
   workspace's screen configuration (`ScreenConfigurations`, the
   `workspaces` settings) and make the KMS path use it: at startup, if a
   saved mode for this monitor (match on the EDID vendor, product and
   serial, not the connector name) is in the current mode list, set it;
   otherwise keep the CRTC's mode. A saved mode the monitor no longer offers
   must never be forced.
4. **No monitor info.** Implement `GetMonitorInfo` from the connector's EDID
   blob (`DRM_MODE_CONNECTOR` `EDID` property): vendor, product name, serial,
   physical size, and the min/max frequencies if the EDID has a range
   descriptor. The Screen panel shows these.
5. **Colour depth.** The scanout is `XRGB8888` only. The panel must not
   offer 8/15/16-bit modes that `SetMode` cannot do; return only `B_RGB32`
   modes from `GetModeList`, and say what the panel shows.
6. **Revert works.** The panel's timed revert (`AlertWindow`) and
   "Revert" button restore the previous mode through the same `SetMode`.
   Make sure a failed modeset leaves the old mode on the screen, and that
   app_server's windows, the cursor and Deskbar are re-laid out after a size
   change (frame buffer changed notification, workspace and screen frame).
7. **Brightness** on laptops: `SetBrightness`/`GetBrightness` through
   `/sys/class/backlight/*/brightness` for the backlight that belongs to this
   connector (match by the device link). Desktops keep `B_NOT_SUPPORTED`.
   No helper daemon; app_server runs as root.
8. **The fbdev fallback** keeps its single mode and keeps returning real
   errors for what it cannot do. Do not change `LinuxFBHWInterface` beyond
   what the Screen panel needs to show it honestly.

Out of scope: more than one monitor (G37 left it out too), hotplug
(`NETLINK_KOBJECT_UEVENT` later), hardware cursor, GBM.

## Tests

- Host gtest on fake data: EDID parsing (use a real 256-byte EDID: the test
  PC's TV, a Samsung with a 1366x768 panel, preferred 1366x768@59.79,
  1280x720, and CEA modes including 1080i60/50 and 1080p24/25/30/50/60;
  add one ordinary 1920x1080 monitor), mode matching (1080i60 vs 1080p30
  must pick different modes), `ProposeMode` within and outside limits, the
  saved-mode lookup by EDID identity, and a saved mode that is no longer
  offered being ignored.
- QEMU (own guest, own ports; bochs and `-device virtio-vga`, both KMS):
  the Screen panel lists the modes; switch to another resolution with the
  panel (scripted with `hey` or a test program), screendump; let the revert
  timer run out, screendump (back to the old mode); switch and keep, reboot
  the guest, screendump (the kept mode came back).
- `ctest` passes, `link_probe.sh` 0, `shim_audit.sh` 0 unregistered.

## Real hardware

COMMON.md 4b: list the commands, they get run on the PC. On the test PC
(R9 290X, amdgpu on `card1`, Samsung TV on HDMI-A-1): the panel lists
1366x768 (preferred), 1280x720 and the 1080 modes, with 1080i shown as
interlaced; the monitor name reads SAMSUNG; switching to 1280x720 and
letting the revert run out returns to 1366x768.

## Done when

- Gaps 1-7 closed or reported with the reason, the tests above, screendumps
  of the panel and of a switch, a revert and a kept mode after reboot.
- The 7-item report from COMMON.md, with the PC commands.
