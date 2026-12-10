#ifndef KANSO_VOLUMES_H
#define KANSO_VOLUMES_H

// Which volumes are desktop disks: kanso_volume_on_desktop (libkanso,
// fs/desktop_volume.h has the rules and the pseudo-filesystem list).
#include <kanso_volume.h>

// Node-monitor opcodes the watcher delivers: B_ENTRY_CREATED,
// B_ENTRY_REMOVED, B_ENTRY_MOVED (IN_MOVED_FROM/TO), B_STAT_CHANGED,
// B_ATTR_CHANGED (IN_ATTRIB), and B_DEVICE_MOUNTED / B_DEVICE_UNMOUNTED
// from a /proc/self/mountinfo poll (B_WATCH_MOUNT). PoseView and
// TrashWatcher already handle the mount opcodes.
// Not delivered:
//   B_WATCH_INTERIM_STAT — no separate opcode; stat changes arrive as
//     B_STAT_CHANGED, just not at Kanso's interim rate.
//   B_QUERY_UPDATE — live queries. Query windows show
//     "Queries not supported yet" instead (see KansoQuery.h) until FS-007.

#endif
