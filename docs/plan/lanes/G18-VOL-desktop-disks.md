# Grok 18: disks on the desktop and Tracker windows (lane VOL)

Lane: `VOL`. Directories: `src/renku/kits/storage/VolumeRoster.cpp` (+ `Volume.cpp`
if needed), `src/renku/libs/librenku/fs/volume.cpp`, `src/renku/kits/tracker/`
(PoseView, DesktopPoseView, RenkuVolumes, TrackerSettings/TrackerDefaults, the
Disks window), their tests, and `docs/plan/API_DIFFERENCES.md`. Task ID: FS-012.
Read `COMMON.md`, CLAUDE.md ("No shoehorning", dev loop), and look at
`scripts/renku-dev.sh` and `scripts/renku-app-smoke.sh`.
Runs in parallel with G19 (Deskbar menu). **Don't touch** `scripts/renku-mimedb.sh`,
`scripts/renku-stage.sh`, `src/renku/apps/Deskbar/`, `src/renku/data/`. G19 owns them.

## The problem

Tracker draws the desktop (the Trash icon shows), but there is no disk icon, so
there is no way to open a Tracker window. On Haiku the desktop shows the boot
volume, and double-clicking it opens a folder window. Three concrete causes
(check them yourself and look for more):

1. `BVolumeRoster::GetBootVolume()` resolves `kBootVolumePath = "/boot"`
   (`VolumeRoster.cpp:22`). Renku has no `/boot`. The boot volume on Linux is the
   filesystem mounted at `/`. Everything that asks for the boot volume fails:
   Tracker, the Disks window, the mount menu, and `find_directory(..., volume)`
   callers.
2. `BPoseView::CreateVolumePose()` (PoseView.cpp ~1766) skips a volume when "the
   volume is mounted at a directory of a persistent volume". It finds that
   parent volume through the root entry's `ref.device`. For `/`, the parent of the
   root directory is the root directory itself, which is persistent, so the system
   disk is always skipped. Haiku's model has a non-persistent rootfs at `/` with
   volumes mounted under it. On Linux the system disk *is* `/`.
3. `kDefaultShowDisksIcon = false` (TrackerDefaults.h). Check upstream and what the
   desktop does with each setting (`AddVolumePoses`: with ShowDisksIcon on, the
   desktop shows one "Disks" icon for `/`; with it off, it shows one icon per
   volume). Pick the behaviour that matches Haiku's default desktop and say which.

The guest's mounts: `/` is ext4 (`/dev/root`). Also mounted: devtmpfs, proc, sysfs,
tmpfs on `/tmp`, `/dev/shm` and `/run`, and devpts. `RenkuVolumes.cpp` already hides
the pseudo filesystems.

## What to build

- **Boot volume = the volume at `/`.** Fix `GetBootVolume` (one code path, no `/boot`
  anywhere in the storage kit). Grep `src/renku` for other `"/boot` literals in the
  storage and tracker kits and map each one to `find_directory` or the real Linux
  path. List the ones you leave and why.
- **Desktop volumes on Linux.** Define what goes on the desktop:
  - the root filesystem (named by its volume label if it has one, else the
    hostname or "System"; say which and why);
  - every other persistent, user-visible mount (`/home` if separate, `/mnt/*`,
    `/media/*`, `/run/media/<user>/*`);
  - never the pseudo filesystems.

  Fix the parent-volume test so `/` passes and a volume mounted inside it (like
  `/home`) still shows. On Haiku nested volumes are hidden because they live
  under `/boot`. On Linux, `/home` on its own disk is a real separate volume.
  Decide and say which. Keep this in `RenkuVolumes.cpp` as the one place for the
  Linux volume policy.
- **Opening it.** Double-clicking the disk opens a Tracker folder window at `/`,
  with icons, list and icon views, and navigation into subfolders. The Home folder
  should be one double-click away. Check what upstream's default desktop has
  (`src/haiku-upstream/data/` and the `first_login` and settings scripts) and
  match it, for example a Home link if upstream puts one there.
- **Mount and unmount notifications.** `BVolumeRoster::StartWatching` must deliver
  `B_DEVICE_MOUNTED` and `B_DEVICE_UNMOUNTED` when mounts change, so a disk mounted
  later appears on the desktop. Linux reports mount table changes as
  `POLLPRI`/`EPOLLPRI` on `/proc/self/mountinfo`. Use that, not polling. Test it
  in the guest with `mount -t tmpfs` / a loop-mounted ext4 image under `/mnt`.
- `fs_info` details Tracker shows (volume name, capacity, free space, read-only,
  icon): check that each is right for ext4 and for the loop mount.
  `get_device_icon` should give a disk icon. If Renku has no device icons, use
  the generic volume icon from the MIME database (`application/x-vnd.Be-volume`
  is in `/usr/share/renku/mime_db` now). Don't leave the icon blank.

## Tests

- GTest (host): `GetBootVolume` returns the volume of `/`. `next_dev` and
  `fs_stat_dev` agree with `/proc/self/mountinfo`. The desktop-visibility policy
  covers `/`, `/home`, `/mnt/x`, `/media/x`, `/proc`, `/run`, `/tmp` and
  `/dev/shm`, with the expected answers in a table.
- QEMU guest (your own, headless, with its own SSH port and monitor socket; never
  the host desktop). Show each step with a screendump:
  1. the desktop shows the disk icon;
  2. double-clicking it opens a window at `/` (drive it with the
     `mouse_move`/`mouse_button` commands on the QEMU monitor, or launch
     `Tracker /` over SSH);
  3. a loop-mounted volume under `/mnt` appears on the desktop, and disappears
     after `umount`.
- `scripts/renku-app-smoke.sh --port <P> Tracker` stays OK.

## Done when
- The disk icon is on the desktop, opens a working window, and mounts and
  unmounts show up live.
- ctest passes, `link_probe.sh` 0, `shim_audit.sh` 0 unregistered.
- `API_DIFFERENCES.md` gets a section on the boot volume and the desktop volume
  policy on Linux.
- The 7-item report from COMMON.md, plus the screendumps, and the list of `/boot`
  literals found and what each became.
