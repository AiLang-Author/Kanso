#include "fs/index_query.h"

#include "fs/query_scan.h"

#include <errno.h>

#include <dirent.h>

#include <fs_index.h>

namespace renku {
namespace fs {

namespace {

class UnsupportedIndexQuery : public IndexQueryBackend {
};

IndexQueryBackend gDefault;
IndexQueryBackend* gBackend = &gDefault;

}  // namespace

status_t
IndexQueryBackend::CreateIndex(dev_t, const char*, uint32, uint32)
{
	return B_UNSUPPORTED;
}

status_t
IndexQueryBackend::StatIndex(dev_t, const char*, struct index_info*)
{
	return B_UNSUPPORTED;
}

status_t
IndexQueryBackend::OpenQuery(dev_t device, const char* query, size_t length,
	uint32, port_id, int32)
{
	// A positive file descriptor. CreateIndex stays B_UNSUPPORTED: this
	// walks the volume and reads xattrs. Live updates are not delivered.
	return open_scanned_query(device, query, length);
}

IndexQueryBackend&
index_query_backend()
{
	return *gBackend;
}

void
set_index_query_backend(IndexQueryBackend* backend)
{
	gBackend = backend ? backend : &gDefault;
}

// Haiku libroot stores the status in errno and often returns -1. Callers in
// mkindex and rmindex print strerror(errno). The return value stays the
// status_t: L5_FsTest expects B_UNSUPPORTED, not -1.
static status_t
return_index_status(status_t status)
{
	if (status < 0)
		errno = status;
	return status;
}

extern "C" int
fs_create_index(dev_t device, const char* name, uint32 type, uint32 flags)
{
	return return_index_status(
		index_query_backend().CreateIndex(device, name, type, flags));
}

extern "C" int
fs_remove_index(dev_t device, const char* name)
{
	(void)device;
	(void)name;
	// No backend hook yet. FS-007 replaces this with the real removal.
	return return_index_status(B_UNSUPPORTED);
}

extern "C" int
fs_stat_index(dev_t device, const char* name, struct index_info* info)
{
	return return_index_status(
		index_query_backend().StatIndex(device, name, info));
}

extern "C" DIR*
fs_open_index_dir(dev_t device)
{
	(void)device;
	errno = B_UNSUPPORTED;
	return NULL;
}

extern "C" int
fs_close_index_dir(DIR* indexDirectory)
{
	if (indexDirectory == NULL) {
		errno = B_BAD_VALUE;
		return B_BAD_VALUE;
	}
	return closedir(indexDirectory);
}

extern "C" struct dirent*
fs_read_index_dir(DIR* indexDirectory)
{
	if (indexDirectory == NULL) {
		errno = B_BAD_VALUE;
		return NULL;
	}
	return readdir(indexDirectory);
}

extern "C" void
fs_rewind_index_dir(DIR* indexDirectory)
{
	if (indexDirectory != NULL)
		rewinddir(indexDirectory);
}

extern "C" int
_kern_open_query(dev_t device, const char* query, size_t queryLength,
	uint32 flags, port_id port, int32 token)
{
	return index_query_backend().OpenQuery(device, query, queryLength, flags,
		port, token);
}

}  // namespace fs
}  // namespace renku
