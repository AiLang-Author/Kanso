#include "fs/index_query.h"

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
IndexQueryBackend::OpenQuery(dev_t, const char*, size_t, uint32, port_id, int32)
{
	return B_UNSUPPORTED;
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

extern "C" int
fs_create_index(dev_t device, const char* name, uint32 type, uint32 flags)
{
	return index_query_backend().CreateIndex(device, name, type, flags);
}

extern "C" int
fs_stat_index(dev_t device, const char* name, struct index_info* info)
{
	return index_query_backend().StatIndex(device, name, info);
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
