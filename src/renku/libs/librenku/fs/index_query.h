// Index and query backend. Ext4BFS (FS-007) can still replace the scan.
// CreateIndex and StatIndex stay B_UNSUPPORTED. OpenQuery walks the
// volume and matches typed xattrs. There is no on-disk index.
#ifndef RENKU_FS_INDEX_QUERY_H
#define RENKU_FS_INDEX_QUERY_H

#include <sys/types.h>

#include <OS.h>
#include <SupportDefs.h>

struct index_info;

namespace renku {
namespace fs {

class IndexQueryBackend {
public:
	virtual ~IndexQueryBackend() = default;

	virtual status_t CreateIndex(dev_t device, const char* name, uint32 type,
		uint32 flags);
	virtual status_t StatIndex(dev_t device, const char* name,
		struct index_info* info);
	virtual status_t OpenQuery(dev_t device, const char* query, size_t length,
		uint32 flags, port_id port, int32 token);
};

IndexQueryBackend& index_query_backend();

// Not owned. nullptr restores the unsupported backend. For FS-007.
void set_index_query_backend(IndexQueryBackend* backend);

}  // namespace fs
}  // namespace renku

#endif  // RENKU_FS_INDEX_QUERY_H
