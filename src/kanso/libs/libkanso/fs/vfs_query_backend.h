// PostgreSQL index and query backend. Simple attribute comparisons go
// through FileTree_Query / FileTree_QueryPredicate. Compound expressions,
// globs, and stat fields (name, size, last_modified) stay on the xattr walk.
// FileTree_StatIndex returns only the type code, so index_info.creation_time
// stays 0.
#ifndef KANSO_FS_VFS_QUERY_BACKEND_H
#define KANSO_FS_VFS_QUERY_BACKEND_H

#include "fs/index_query.h"

#include <stdint.h>

#include <string>

struct FileTreeAPI;

namespace kanso {
namespace fs {

struct DocumentQuery {
	std::string attr;
	std::string op;
	std::string value;
};

// One attribute comparison. False for compounds, globs, numbers, and the
// stat fields name, size, and last_modified.
bool document_query_parts(const char* text, size_t length, DocumentQuery* out);

class VFSIndexQueryBackend : public IndexQueryBackend {
public:
	VFSIndexQueryBackend(const struct FileTreeAPI* api, int64_t conn);

	status_t CreateIndex(dev_t device, const char* name, uint32 type,
		uint32 flags) override;
	status_t StatIndex(dev_t device, const char* name,
		struct index_info* info) override;
	status_t OpenQuery(dev_t device, const char* query, size_t length,
		uint32 flags, port_id port, int32 token) override;

private:
	// Thread-local session when one is set, otherwise the init connection.
	int64_t session_conn() const;

	const struct FileTreeAPI* fAPI;
	int64_t fConn;
};

// Installs this backend for fs_create_index, fs_stat_index, and
// _kern_open_query. The object lives until the next call. A null api
// or a zero connection restores the directory-walk backend.
void init_vfs_query_backend(const struct FileTreeAPI* api, int64_t conn);

}  // namespace fs
}  // namespace kanso

#endif  // KANSO_FS_VFS_QUERY_BACKEND_H
