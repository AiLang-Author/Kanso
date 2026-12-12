// Volume query by walking a directory tree and reading typed xattrs.
// There is no on-disk index. CreateIndex and StatIndex stay unsupported
// so callers that skip volumes without an index (the roster) do not scan.
#ifndef KANSO_FS_QUERY_SCAN_H
#define KANSO_FS_QUERY_SCAN_H

#include <sys/types.h>

#include <memory>
#include <string>
#include <vector>

#include <SupportDefs.h>

namespace kanso {
namespace fs {

struct QueryHit {
	dev_t dev = 0;
	dev_t pdev = 0;
	ino_t ino = 0;
	ino_t pino = 0;
	std::string name;
};

class QueryCursor {
public:
	QueryCursor();
	~QueryCursor();

	QueryCursor(const QueryCursor&) = delete;
	QueryCursor& operator=(const QueryCursor&) = delete;

	status_t Init(const std::string& root, dev_t device, const char* query,
		size_t length);
	// Hits already collected. Next walks this list. Rewind starts over.
	status_t InitHits(dev_t device, std::vector<QueryHit> hits);
	// Kept until this cursor is destroyed. The VFS backend holds the PG
	// result here so close frees it.
	void Retain(std::shared_ptr<void> resource);
	bool Next(QueryHit* hit);
	// Put a hit back when the caller's dirent buffer cannot hold it.
	void PushBack(QueryHit hit);
	// Returned after the directory walk. A snapshot cursor returns these
	// from Next along with the hits passed to InitHits.
	void AppendHits(std::vector<QueryHit> hits);
	void Rewind();

private:
	struct State;
	std::unique_ptr<State> state_;
};

// When path is non-null, OpenQuery walks that directory instead of the
// volume mount. Host tests set this so a query does not walk the disk
// that holds the user's home. Null restores the real mount point.
void set_query_scan_root(const char* path);

// Positive virtual fd, or a negative status_t. The walk starts on the
// first read, so opening and closing does not scan.
int open_scanned_query(dev_t device, const char* query, size_t length);

}  // namespace fs
}  // namespace kanso

#endif  // KANSO_FS_QUERY_SCAN_H
