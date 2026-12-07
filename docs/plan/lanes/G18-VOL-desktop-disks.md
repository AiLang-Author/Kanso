# Grok 18: desktop disks (lane VOL)

Lane: `VOL`. Directories: `src/renku/libs/librenku/fs/volume.cpp`,
`src/renku/libs/librenku/fs/node_monitor.cpp` (+ its test),
`src/renku/kits/storage/VolumeRoster.cpp`,
`src/renku/kits/tracker/` (`PoseView.cpp`, `Model.cpp`, `IconCache.cpp`,
`FSUtils.cpp`, `Tracker.cpp`). Task IDs: VOL-001 and up.
Runs in parallel with G19 (Deskbar menu). Don't touch `scripts/renku-stage.sh`,
`scripts/renku-mimedb.sh`, `src/renku/apps/Deskbar/`, `src/renku/data/` or the
tracker kit's `VirtualDirectory*` files. G19 owns them. Work in `~/renku-wt/VOL`
(branch `lane/VOL`).
Read `COMMON.md`, CLAUDE.md (no shoehorning, dev loop), and
`kits/tracker/RenkuVolumes.h`. G4 already fills `fs_info` from
`/proc/self/mountinfo`. G8 already hides pseudo filesystems in
`RenkuVolumeVisibleOnDesktop`. Do not redo either.

Tracker can list a folder. The desktop still has no disk icon for the
guest's own root filesystem, and a disk mounted later never appears.
`B_WATCH_MOUNT` listeners are recorded and not told.

## What is wrong

Confirm each of these on the current tree before editing. If one is
already fixed, say so and skip it.

- `BPoseView::CreateVolumePose` treats `entry_ref.device` of the volume
  root as the parent volume, then returns when that volume is persistent.
  On Haiku that device is the filesystem which contains the mount point
  (see the comment in `PoseView.cpp` around `B_ENTRY_REMOVED` on `"/"`:
  the vnode is the volume, the device is the parent). On Linux, `stat` of
  the mount point returns the mounted filesystem, so
  `BDirectory::GetEntry` + `BEntry::GetRef` (`SetTo(dir, ".")`) reports
  the volume itself. Every persistent volume, including `/`, is dropped.
- `BVolumeRoster::GetBootVolume` calls `dev_for_path("/boot")`.
  `librenku/image/paths.cpp` already treats `st_dev` of `"/"` (and `0`
  and `(dev_t)-1`) as the boot volume. `/boot` is not that volume.
  `WellKnowEntryList` registers `B_BOOT_DISK` as the node of `"/boot"`,
  so `R_BootVolumeIcon` is never chosen for `/`.
- `volume_name("/")` in `fs/volume.cpp` returns `"Root"`.
  `BVolume::GetName` is what Tracker prints on the pose.
- `BVolume::GetIcon` calls `get_device_icon`, which `ioctl`s
  `B_GET_ICON` on the block device. Linux has no such ioctl.
  `IconCache` then falls through to the `application/x-vnd.Be-volume`
  MIME icon. A miss there is a blank pose.
- `Model::SetupBaseType` promotes a volume to `kRootNode` when
  `NodeRef` device and inode equal the `entry_ref` device and directory.
  That match is the Linux `stat` result above, so `/` becomes the root
  folder icon (`R_RootIcon`) instead of a disk.
- `node_monitor.cpp` stores `B_WATCH_MOUNT` listeners and does not
  deliver them. The comment says a mountinfo watch was never installed.
  inotify does not report mounts. `deliver()` calls `gSink`, and the
  default sink is `NoopSink`. Nothing in the tree except the L5 test
  calls `set_node_monitor_sink`. Tracker handles `B_DEVICE_MOUNTED` and
  `B_DEVICE_UNMOUNTED` (`PoseView.cpp`, `TrashWatcher.cpp`); the
  messages never arrive.
- Unmount posts `kUnmountVolume` to `application/x-vnd.Haiku-mount_server`
  (`TTracker::MountServer`). That server is Haiku's automounter
  (`src/haiku-upstream/src/servers/mount/`), which walks
  `BDiskDeviceRoster`. It is not built. The menu does nothing.

Defaults stay as they are: `kDefaultMountVolumesOntoDesktop` is true,
`kDefaultShowDisksIcon` is false. The desktop wants one pose per disk,
not a single Disks icon. Do not flip the defaults to hide a missing pose.

## VOL-001: which mounts are desktop disks

A desktop disk is:

- the boot volume, the filesystem mounted at `/`, and
- any other mount `RenkuVolumeVisibleOnDesktop` already accepts whose
  mountinfo root (the field before the mount point, the path inside the
  filesystem) is `"/"` — a filesystem root, not a bind of a subdirectory.

Do not hide a mount only because its mount-point directory lives on `/`.
That is true of every Linux mount except the root mount, including a
USB stick at `/media/...`. The Haiku "parent is persistent" check does
not mean that here. Decide from mountinfo, and do not make `stat` lie.

Still hidden, by the existing filter or by the bind rule:

- proc, sysfs, cgroup, devtmpfs, tmpfs, and the other types
  `RenkuVolumeVisibleOnDesktop` rejects, and anything under
  `/proc`, `/sys`, `/dev`, `/run`
- a bind or subtree mount (mountinfo root is not `"/"`)
- a second mount of a `dev_t` already shown

`B_FS_IS_PERSISTENT` stays what `fill_info` sets. Do not mark tmpfs
persistent so it can sneak past `IsPersistent()`.

Set `B_FS_IS_SHARED` for `nfs`, `nfs4`, `cifs`, `smb3`, and `smbfs`.
Tracker already skips shared volumes unless
`MountSharedVolumesOntoDesktop` is on (the default is on). Other
filesystems are not shared.

Name: read the filesystem label with `FS_IOC_GETFSLABEL` on the mount.
Empty label and mount point `/` is the name `Renku`. Empty label
otherwise stays the last path component (`usb`, not the whole path).
Do not call the disk `Haiku`, and do not leave `/` named `Root`.

`_kern_write_fs_info` stays `B_NOT_SUPPORTED`. Renaming a volume from
Tracker fails visibly. Do not pretend the label changed.

## VOL-002: the boot volume is `/`

`GetBootVolume` returns the volume `dev_for_path("/")` returns.
`0` and `(dev_t)-1` keep the meaning `paths.cpp` documents.

`WellKnowEntryList`'s `B_BOOT_DISK` entry is the node of `/`, so
`IconCache::GetWellKnownIcon` selects `R_BootVolumeIcon` for that pose.
Other disks use `R_HardDiskIcon` (the `application/x-vnd.Be-volume`
icon Tracker installs, or the resource directly when that MIME icon is
missing). `R_BootVolumeIcon` and `R_HardDiskIcon` are already in
`TrackerIcons.rdef`. Do not invent art, and do not `ioctl` `B_GET_ICON`.

`CanUnmountSelection` / `UnmountSelectedVolumes` refuse the boot volume
once `GetBootVolume` is this volume. Unmount of `/` is not implemented.

Grep for `"/boot"` used as the boot disk (`GetBootVolume`,
`WellKnowEntryList`, `Model::WatchVolumeAndMountPoint`'s `"boot"`
branch). Fix the ones that identify the boot disk. Leave `find_directory`
paths that really are the `/boot` configuration directory
(`paths.cpp`) alone.

## VOL-003: the pose stays a volume

`CreateVolumePose` builds the pose for the mounts VOL-001 selected.
The displayed name is `BVolume::GetName`. The pose stays `kVolumeNode`.
`/` must not be promoted to `kRootNode` just because `entry_ref` and
`node_ref` carry the same Linux `stat` result.

Double-click opens that volume's root directory. The free-space bar uses
`BVolume::Capacity` and `FreeBytes` (`statvfs`). A bar that does not
match `statvfs` is a bug. Do not draw a full bar or a zero bar in place
of a failed stat.

## VOL-004: mount and unmount events

`/proc/self/mountinfo` is pollable: after it is open for reading, a
mount or unmount makes `poll` report `POLLPRI` (Linux 2.6.15). inotify
on that file does not work. Add the fd to the watcher thread that
already polls inotify.

On a change, re-read mountinfo and diff by `dev_t`. Deliver one message
per added or removed device to every listener registered with
`B_WATCH_MOUNT`. Fields match Haiku's
`NodeMonitorService::NotifyMount` / `NotifyUnmount`
(`src/haiku-upstream/src/system/kernel/fs/node_monitor.cpp`):

- mounted: `what` `B_NODE_MONITOR`, `"opcode"` `B_DEVICE_MOUNTED`,
  `"new device"` the new `dev_t`, `"device"` the parent mount's `dev_t`,
  `"directory"` the parent directory inode
- unmounted: `"opcode"` `B_DEVICE_UNMOUNTED`, `"device"` the gone `dev_t`

Tracker reads those names with `RenkuReadDevice` (int32 on the wire,
widened back to `dev_t`). Use that wire. A `dev_t` that does not survive
the int32 round trip is reported and not delivered as a different
volume. Do not add a second field Tracker ignores.

`deliver()` still calls `NoopSink`, so a message built here never
reaches a looper until the sink writes the listener's `port` and
`token`. L6 ports exist; the `TODO(L6-node-monitor-sink)` in
`node_monitor.h` is this hole. Write the flattened `B_NODE_MONITOR`
with `write_port`, the same shape the app kit already unflattens onto a
looper. Do not construct a `BMessenger` in librenku. The same write
carries the create, remove, move, stat, and attribute events the
watcher already builds. A mount-only path that leaves those discarded
means the disk icon appears and the window you open from it never
updates. Check `origin/main` for a sink that already does this before
adding a second one.

PoseView and TrashWatcher already handle the two opcodes. Do not add a
parallel desktop watcher.

## VOL-005: unmount from the menu

Do not port `src/servers/mount/` or the disk device kit. DriveSetup
stays unported.

`kUnmountVolume` for a non-boot desktop disk calls `umount(2)` on that
volume's mount point (`BVolume::GetRootDirectory`, then the path).
`EPERM` is `B_PERMISSION_DENIED`, `EBUSY` is `B_BUSY`, anything else is
`B_FROM_POSIX_ERROR`. The user sees the error. `MNT_DETACH` and a
`B_OK` returned without an unmount are both forbidden. After a real
unmount, VOL-004 removes the pose. The guest image runs Tracker as
root, so `umount(2)` from the Tracker process is the privileged path.
Do not add a setuid helper for that.

The Mount item talks to the missing mount server. `SendMessage` failing
must not look like the volume mounted. Show an error that mounting a
device from this menu is not available. Do not scan partitions and do
not implement `fs_mount_volume` as "mount whatever path the message
names."

## Tests

- A table of mountinfo rows: `/` ext4 shown and named from its label or
  `Renku`; `proc` on `/proc` hidden; `tmpfs` on `/run` hidden; a vfat
  mount at `/media/usb` with root `"/"` shown and named `usb` when it
  has no label; a bind of `/usr` onto `/mnt/usr` (root is not `"/"`)
  hidden; `nfs` gets `B_FS_IS_SHARED`.
- `GetBootVolume` is `dev_for_path("/")`, including when `/boot` is
  absent.
- Mount-event diff: add a device, the fake sink (and, once the port
  write exists, a looper) gets `B_DEVICE_MOUNTED` with `"new device"`;
  remove it, `B_DEVICE_UNMOUNTED`. No event for a rewritten mountinfo
  that lists the same devices.
- `ctest` passes. `link_probe.sh` stays 0. Do not restamp
  `docs/plan/link_baseline.txt` if the count is unchanged. `shim_audit.sh`
  stays 0 unregistered.

## Guest

Your own QEMU, not port 2223 and not a guest another lane already
booted. Copy `~/renku-br/images/rootfs.ext2`, boot it like
`run-qemu.sh --headless` with your own SSH port and monitor socket.
`scripts/renku-dev.sh --port <P> --no-tests`. Do not `make` an image
while any QEMU has a rootfs open, and do not write the host's
`/dev/fb0`.

Start `/usr/bin/Tracker` if the session did not. If it still does not
start at boot, list that as an init gap (G11). Do not rewrite the
service table in this lane to paper over it.

Screendump through the monitor socket:

- The desktop shows one disk for `/`, with the boot-volume icon and the
  VOL-001 name. Not a generic folder, not a blank pose, not an icon
  named `Root` or `.`.
- Double-click opens `/`.
- On the guest, `mkfs` a file and `mount -o loop` it on a new directory
  (the guest is root; do not do this on the host). A second disk icon
  appears without restarting Tracker. `umount`, or Unmount on that
  pose, and the icon goes away. A busy unmount shows an error and
  leaves the icon.
- The screendumps are in the report.

## Do not

- Port DriveSetup, `BDiskDevice`, or `src/servers/mount`.
- Show every mountinfo row.
- Return `B_OK` for an unmount, a rename, or a mount that did not happen.
- Change host mounts, host `/dev/fb0`, or another lane's QEMU.
- Shoehorn a Haiku `dev_t` by hiding Linux `stat` results.

## Done when

- The two screendumps (boot disk alone, then boot disk plus the loop
  mount) show real icons and names.
- Unmount removes the second icon, or the report quotes the error the
  menu showed.
- ctest passes, probe 0, shim audit 0 unregistered.
- The 7-item report from COMMON.md.
