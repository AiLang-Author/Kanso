// In-process FileTree linkage used by the unit tests. The pointer from
// FileTreeAPI_Init is not valid in another process, and Init does not
// publish it. Ported apps reach FileTree through the abstract socket
// \0kanso/filetree that PID 1 serves on its display_server connection
// (fs/vfs_session.cpp). Host files stay on user.kanso xattrs.
// Document queries still walk those xattrs: the query backend needs this
// in-process pool. The filetree volume stays unregistered. Its mount
// point is "/" and registering it would claim every absolute path.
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
