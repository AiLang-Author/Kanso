# Grok 31: a small Linux-native mount_server (lane MOUNT)

Lane: `MOUNT`. Directories: new `src/kanso/servers/mount/`, the mount-related
parts of `src/kanso/kits/tracker/` (`MountMenu.cpp`, `MountServer.h`,
`AutoMounterSettings.cpp`, the `kUnmountVolume`/`kMountVolume`/`kMountAllNow`
cases in `Tracker.cpp`), the mount service row in `src/kanso/init/`,
`scripts/kanso-stage.sh`, `config/buildroot/board/kanso/qemu-x86_64/run-qemu.sh`
(test disks only), their tests and `docs/plan/API_DIFFERENCES.md`.
Task IDs: FS-020 and up.
Work in `~/kanso-wt/MOUNT` on branch `lane/MOUNT`, from current main.
Read `COMMON.md` and CLAUDE.md ("No shoehorning", "Linux syscall strategy").
G23 (Deskbar) and G30 (teams) also touch Tracker and init. Keep your changes to
the files above.

## The problem

Kanso has no mount_server. Tracker's Mount menu can only unmount (Tracker calls
`umount(2)` itself), and "Mount all" and "Settings..." are greyed out until a
mount_server runs (`81fc93b`). A USB stick or a second disk never appears.

Kanso's mount_server (`src/haiku-upstream/src/servers/mount/AutoMounter.cpp`,
about 1,000 lines) is built on the disk device API (`BDiskDeviceRoster`,
`BDiskDevice`, `BPartition`: 42 uses). Kanso has none of that API, and it needs
a Kanso kernel disk-device manager underneath.

## The decision: smaller, not a port

The user wants **less code** here. Don't port AutoMounter.cpp, and don't build
the disk device kit to support it. Write a small server that does mount_server's
job on Linux and speaks the protocol Tracker already uses. Take upstream's
behavior and settings as the spec, not its code. Aim for a few hundred lines
plus tests. If it grows past about 800, stop and report why.

What it uses, all of it already in the image:
- **Finding partitions:** `/sys/class/block/*` (`partition`, `size`, `removable`,
  `ro`, the `device` link) and **libblkid** (`BR2_PACKAGE_UTIL_LINUX_LIBBLKID` is
  selected) for filesystem type, label and UUID. Use `blkid_new_probe_from_filename`
  and its value calls; don't shell out to `blkid`.
- **Hotplug:** a `NETLINK_KOBJECT_UEVENT` socket for `block` add/remove/change
  events, in the server's `epoll` loop. No udev. If a `/dev` node isn't there yet
  when the event arrives (devtmpfs is usually first), wait for it with inotify on
  `/dev`, not a sleep.
- **Mounting:** `mount(2)` and `umount2(2)`, with an fs-type allow-list from the
  kernel config (check `/proc/filesystems`; ext4, vfat and iso9660 are built in).
  No libmount.
- **What is mounted:** `/proc/self/mountinfo`. Reuse libkanso's parser and
  `classify_desktop_volumes` (`libs/libkanso/fs/volume.cpp`); don't write a second
  one.
- **Mount points:** `/media/<label>`, or `/media/<device name>` with no label;
  handle clashes. **Not `/run/...`**: `classify_desktop_volumes` hides mounts
  under `/run`, so they would never reach the desktop. Remove the directory
  after unmount if the server created it.
- **Eject:** `ejectWhenUnmounting` for optical drives uses `CDROMEJECT` on the
  device. Skip it for other media and say so.

## The protocol (`MountServer.h`)

Keep Kanso's message codes and field names so Tracker's settings panel works
unchanged:
- `kGetAutomounterParams` / `kSetAutomounterParams`: the booleans in
  `AutoMounterSettings.cpp` (`autoMountAll`, `autoMountAllBFS`, `initialMountAll`,
  `initialMountAllBFS`, `initialMountRestore`, `suspended`, `rescanNow`,
  `ejectWhenUnmounting`).
  - Settings persist in the user settings directory (`find_directory`), file
    `mount_server`, as a flattened BMessage like upstream.
  - "BFS" options have no BFS volumes here. Decide what they mean (ignore them,
    or treat them as "Kanso-native filesystems", which is none). Write it down,
    and keep the checkboxes from lying: if they can't do anything, Tracker greys
    them out.
- `kMountVolume`: mount one partition. Tracker needs to say which one, and today
  it can't list unmounted partitions without the disk device API. **Add one
  Kanso message**, for example `kGetMountablePartitions`, that returns the
  partitions with device path, label, fs type, size and mounted state. Tracker's
  `MountMenu` lists them from that reply. Document the new message in
  `API_DIFFERENCES.md`.
- `kMountAllNow`, and `kUnmountVolume`: unmount, plus eject if set. Tracker's
  `kUnmountVolume` case sends to mount_server when one is running and keeps its
  own `umount(2)` only as the fallback when none is.
- `kVolumeMounted`: send it to Tracker the way upstream does, if Tracker uses it.
  Check; otherwise leave it out.

At boot: honor `initialMountAll` / `initialMountRestore` (remember what was
mounted at the last shutdown, like upstream). Never touch `/`, or anything
mounted before the server started that it didn't mount itself, including
`/boot`-style system mounts and swap.

## Service and safety

- An Init service row (`restart_policy 'always'`), run as root, started before
  Tracker. Messages come over the cross-process transport. Check that it
  refuses requests from other uids the way the transport's uid check allows, or
  say what protects it.
- Never mount anything read-write that the kernel reports `ro`. Mount with
  `nosuid,nodev` (removable media is untrusted). Add `noexec` too unless that
  breaks something Kanso users expect, and report which.
- An unclean filesystem fails to mount with an error to the user (a Tracker
  alert), not a silent skip and not an fsck.

## Tests

- GTest (host): settings round trip and persistence; partition listing against
  a fake `/sys/class/block` tree plus small committed filesystem images (ext4,
  vfat, iso9660) probed by libblkid through loop-free file probes; mount-point
  naming and clashes; the allow-list; uevent parsing from captured messages.
  **Never mount or unmount anything on the host.** The host is the user's
  desktop. Mount tests run only in the guest.
- QEMU guest (your own, headless, with its own SSH port and monitor socket; never
  the host desktop):
  - boot with an extra virtio disk (ext4 and vfat partitions, built from a
    scratch image file) and check `initialMountAll` mounts both and they appear
    on the desktop (screendump);
  - hotplug a `usb-storage` vfat image through the QEMU monitor
    (`drive_add` + `device_add`) and see it mounted and on the desktop, then
    unmount it from Tracker's Mount menu and `device_del` it;
  - the settings panel opens, saves, and keeps its values after a server
    restart;
  - mount, unmount and "Mount all" from the Mount menu; a CD image with eject.

## Done when

- Volumes mount at boot and on hotplug, show on the desktop, and unmount from
  Tracker. The Mount menu's items are enabled and do what they say.
- The server's line count, and every upstream behavior left out, with the reason.
- ctest passes, `link_probe.sh` 0, `shim_audit.sh` 0 unregistered.
- The 7-item report from COMMON.md, plus the new message, the mount options
  chosen, and the screendumps.
