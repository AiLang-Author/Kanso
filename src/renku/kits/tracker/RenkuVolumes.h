#ifndef RENKU_VOLUMES_H
#define RENKU_VOLUMES_H

// Desktop volume filter. Mounts come from /proc/self/mountinfo (lane L5's
// BVolumeRoster). Pseudo filesystems are hidden the way file managers hide
// them: proc, sysfs, cgroup, devtmpfs, and tmpfs under /run, /dev, /sys, /proc.
// A real filesystem (ext4, btrfs, vfat, ...) stays visible, including "/".
bool RenkuVolumeVisibleOnDesktop(const char* fsType, const char* mountPoint);

// Node-monitor opcodes L5's inotify path delivers: B_ENTRY_CREATED,
// B_ENTRY_REMOVED, B_ENTRY_MOVED (IN_MOVED_FROM/TO), B_STAT_CHANGED,
// B_ATTR_CHANGED (IN_ATTRIB). Tracker already handles those.
// Not delivered, and not required for the window to stay consistent:
//   B_DEVICE_MOUNTED / B_DEVICE_UNMOUNTED (B_WATCH_MOUNT) — desktop volume
//     icons and TrashWatcher do not update on mount until something emits
//     these. Handlers no-op when the message never arrives.
//   B_WATCH_INTERIM_STAT — no separate opcode; stat changes arrive as
//     B_STAT_CHANGED, just not at Haiku's interim rate.
//   B_QUERY_UPDATE — live queries. Query windows show
//     "Queries not supported yet" instead (see RenkuQuery.h) until FS-007.

#endif
