/*
 * Copyright 2006-2012, Haiku, Inc. All Rights Reserved.
 * Distributed under the terms of the MIT License.
 *
 * Authors:
 *		Axel Dörfler, axeld@pinc-software.de
 */


/*!	Note, this class don't provide any locking whatsoever - you are
	supposed to have a BPrivate::AppServerLink object around which
	does the necessary locking.
	However, this is not enforced in the methods here, you have to
	take care for yourself!
*/


#include "ServerMemoryAllocator.h"

#include <new>
#include <unistd.h>

#include "../../libs/librenku/area/renku_area.h"


namespace BPrivate {


ServerMemoryAllocator::ServerMemoryAllocator()
{
}


ServerMemoryAllocator::~ServerMemoryAllocator()
{
	while (!fChunks.empty()) {
		std::map<uint32, chunk_mapping>::iterator it = fChunks.begin();
		chunk_mapping& mapping = it->second;
		delete_area(mapping.local_area);
		fChunks.erase(it);
	}
}


status_t
ServerMemoryAllocator::InitCheck()
{
	return B_OK;
}


status_t
ServerMemoryAllocator::AddChunk(uint32 chunkId, int fd, size_t size,
	bool readOnly, area_id& _area, uint8*& _base)
{
	if (fd < 0 || chunkId == 0 || size == 0)
		return B_BAD_VALUE;

	std::map<uint32, chunk_mapping>::iterator it = fChunks.find(chunkId);
	if (it != fChunks.end()) {
		chunk_mapping& mapping = it->second;
		if (size > mapping.size) {
			status_t status = resize_area(mapping.local_area, size);
			if (status != B_OK) {
				::close(fd);
				return status;
			}
			mapping.size = size;
		}
		mapping.reference_count++;
		::close(fd);
		_area = mapping.local_area;
		_base = mapping.local_base;
		return B_OK;
	}

	void* base = NULL;
	uint32 protection = B_READ_AREA | (readOnly ? 0 : B_WRITE_AREA);
	area_id local = renku_area_import(fd, readOnly
			? "server read-only memory" : "server_memory", &base,
		B_ANY_ADDRESS, protection);
	status_t status = local >= B_OK ? B_OK : static_cast<status_t>(local);
	::close(fd);
	if (status != B_OK)
		return status;

	try {
		chunk_mapping& mapping = fChunks[chunkId];
		mapping.reference_count = 1;
		mapping.local_area = local;
		mapping.local_base = static_cast<uint8*>(base);
		mapping.size = size;
		_area = mapping.local_area;
		_base = mapping.local_base;
	} catch (const std::bad_alloc&) {
		delete_area(local);
		return B_NO_MEMORY;
	}

	return B_OK;
}


void
ServerMemoryAllocator::RemoveChunk(uint32 chunkId)
{
	std::map<uint32, chunk_mapping>::iterator it = fChunks.find(chunkId);
	if (it != fChunks.end()) {
		chunk_mapping& mapping = it->second;
		if (mapping.reference_count-- == 1) {
			delete_area(mapping.local_area);
			fChunks.erase(chunkId);
		}
	}
}


}	// namespace BPrivate
