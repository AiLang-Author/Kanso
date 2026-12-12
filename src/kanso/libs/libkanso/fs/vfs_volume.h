// Synthetic filetree volume. It is not a line in /proc/self/mountinfo.
// register_vfs_volume inserts it. Until that call, next_dev, fs_stat_dev,
// and dev_for_path stay on the host mounts.
#ifndef KANSO_FS_VFS_VOLUME_H
#define KANSO_FS_VFS_VOLUME_H

#include <sys/types.h>

namespace kanso {
namespace fs {

// major 0 is the unnamed device class. Minor 255 is not a host st_dev
// this tree stats. Pass another dev_t if that one is already taken.
// (dev_t)-1 is ignored: next_dev uses it as the end of the list.
void register_vfs_volume(dev_t dev);

// Drops the synthetic volume. Host mounts stay.
void unregister_vfs_volume();

}  // namespace fs
}  // namespace kanso

#endif  // KANSO_FS_VFS_VOLUME_H
