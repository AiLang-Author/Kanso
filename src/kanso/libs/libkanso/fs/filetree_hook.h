// Process-wide FileTree linkage. Init (or a test) publishes the pool
// pointer from FileTreeAPI_Init and the PG connection it should use.
// A descriptor with vfs_file_id != 0 then uses these function pointers.
// Host descriptors stay on xattrs.
// The same caller installs queries with init_vfs_query_backend
// (fs/vfs_query_backend.h) and registers the volume with
// register_vfs_volume (fs/vfs_volume.h) after the PG connection is up.
// Until those calls, indexes stay unsupported, queries walk xattrs,
// and next_dev does not list the filetree volume.
#ifndef KANSO_FS_FILETREE_HOOK_H
#define KANSO_FS_FILETREE_HOOK_H

#include "fs/filetree_api.h"

#include <stdint.h>

#include <SupportDefs.h>

namespace kanso {
namespace fs {

void set_filetree_api(const struct FileTreeAPI* api, int64_t conn);

// Per-thread connection. set_filetree_api stores its connection here too.
// A zero session leaves the query backend on the connection it captured.
void set_filetree_session(int64_t conn);
int64_t get_filetree_session();

const struct FileTreeAPI* filetree_api();
int64_t filetree_conn();

// Both descriptors must be VFS files. One FileTree_CopyAttrs call.
// B_UNSUPPORTED when either side is still an xattr file.
status_t copy_file_attributes(int src_fd, int dst_fd);

}  // namespace fs
}  // namespace kanso

#endif  // KANSO_FS_FILETREE_HOOK_H
