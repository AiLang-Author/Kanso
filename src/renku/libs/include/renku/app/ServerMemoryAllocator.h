/*
 * Copyright 2006-2011, Haiku, Inc. All Rights Reserved.
 * Distributed under the terms of the MIT License.
 *
 * Authors:
 *		Axel Dörfler, axeld@pinc-software.de
 */
#ifndef SERVER_MEMORY_ALLOCATOR_H
#define SERVER_MEMORY_ALLOCATOR_H


#include <map>

#include <OS.h>


namespace BPrivate {


struct chunk_mapping {
	int32	reference_count;
	area_id	local_area;
	uint8*	local_base;
	size_t	size;
};


class ServerMemoryAllocator {
public:
								ServerMemoryAllocator();
								~ServerMemoryAllocator();

			status_t			InitCheck();

			// Takes ownership of fd. Imports it as a local area (so
			// BBitmap::Area() stays an area_id) keyed by the server's chunk
			// id. readOnly maps PROT_READ. A later call with the same id and
			// a larger size grows the local mapping.
			status_t			AddChunk(uint32 chunkId, int fd, size_t size,
									bool readOnly, area_id& _localArea,
									uint8*& _base);
			void				RemoveChunk(uint32 chunkId);

private:
			std::map<uint32, chunk_mapping>
								fChunks;
};


}	// namespace BPrivate


#endif	// SERVER_MEMORY_ALLOCATOR_H
