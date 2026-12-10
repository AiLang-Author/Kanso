/*
 * Copyright 2001-2005, Haiku.
 * Distributed under the terms of the MIT License.
 *
 * Authors:
 *		Erik Jaesler (erik@cgsoftware.com)
 */

/**	Extra messaging utility functions */

#include <string.h>
#include <ByteOrder.h>

#include <MessageUtils.h>

#include "fs/compat_types.h"

namespace BPrivate {

uint32
CalculateChecksum(const uint8 *buffer, int32 size)
{
	uint32 sum = 0;
	uint32 temp = 0;

	while (size > 3) {
		sum += B_BENDIAN_TO_HOST_INT32(*(int32 *)buffer);
		buffer += 4;
		size -= 4;
	}

	while (size > 0) {
		temp = (temp << 8) + *buffer++;
		size -= 1;
	}

	return sum + temp;
}


/* entry_ref support functions */
status_t
entry_ref_flatten(char *buffer, size_t *size, const entry_ref *ref)
{
	// Wire layout is int32 device + int64 directory + name. In memory those
	// fields are native dev_t/ino_t (64-bit). A device id that does not fit
	// in 32 bits cannot round-trip.
	if (*size < kanso::fs::kWireRefSize)
		return B_BUFFER_OVERFLOW;

	int32 devWire = 0;
	if (!kanso::fs::dev_to_wire(ref->device, &devWire))
		return B_BAD_VALUE;
	int64 dirWire = 0;
	kanso::fs::ino_to_wire(ref->directory, &dirWire);
	memcpy(buffer, &devWire, kanso::fs::kWireDevSize);
	memcpy(buffer + kanso::fs::kWireDevSize, &dirWire, kanso::fs::kWireInoSize);
	*size -= kanso::fs::kWireRefSize;

	size_t nameLength = 0;
	if (ref->name) {
		nameLength = strlen(ref->name) + 1;
		if (*size < nameLength)
			return B_BUFFER_OVERFLOW;

		memcpy(buffer + kanso::fs::kWireRefSize, ref->name, nameLength);
	}
	*size -= nameLength;

	// The directory's path, for a receiver that never opened it
	// (fs/compat_types.h). Only after a name, and only if it fits: the ref
	// stays valid without it.
	size_t pathLength = 0;
	std::string directory;
	if (nameLength > 0
		&& kanso::fs::ref_directory_path(ref->device, ref->directory,
			directory)
		&& directory.size() + 1 <= *size) {
		pathLength = directory.size() + 1;
		memcpy(buffer + kanso::fs::kWireRefSize + nameLength,
			directory.c_str(), pathLength);
	}

	*size = kanso::fs::kWireRefSize + nameLength + pathLength;

	return B_OK;
}


status_t
entry_ref_unflatten(entry_ref *ref, const char *buffer, size_t size)
{
	if (size < kanso::fs::kWireRefSize) {
		*ref = entry_ref();
		return B_BAD_VALUE;
	}

	int32 devWire = 0;
	int64 dirWire = 0;
	memcpy(&devWire, buffer, kanso::fs::kWireDevSize);
	memcpy(&dirWire, buffer + kanso::fs::kWireDevSize, kanso::fs::kWireInoSize);
	ref->device = kanso::fs::dev_from_wire(devWire);
	ref->directory = kanso::fs::ino_from_wire(dirWire);

	if (ref->device != (dev_t)-1 && size > kanso::fs::kWireRefSize) {
		const char* name = buffer + kanso::fs::kWireRefSize;
		size_t rest = size - kanso::fs::kWireRefSize;
		size_t nameLength = strnlen(name, rest);
		if (nameLength == rest) {
			// No NUL inside the field.
			*ref = entry_ref();
			return B_BAD_VALUE;
		}
		ref->set_name(name);
		if (ref->name == NULL) {
			*ref = entry_ref();
			return B_NO_MEMORY;
		}
		// Optional directory path after the name (fs/compat_types.h).
		const char* directory = name + nameLength + 1;
		rest -= nameLength + 1;
		if (rest > 0 && strnlen(directory, rest) < rest) {
			kanso::fs::learn_ref_directory(ref->device, ref->directory,
				directory);
		}
	} else
		ref->set_name(NULL);

	return B_OK;
}


status_t
entry_ref_swap(char *buffer, size_t size)
{
	if (size < kanso::fs::kWireRefSize)
		return B_BAD_VALUE;

	int32 dev = 0;
	memcpy(&dev, buffer, kanso::fs::kWireDevSize);
	dev = B_SWAP_INT32(dev);
	memcpy(buffer, &dev, kanso::fs::kWireDevSize);

	int64 ino = 0;
	memcpy(&ino, buffer + kanso::fs::kWireDevSize, kanso::fs::kWireInoSize);
	ino = B_SWAP_INT64(ino);
	memcpy(buffer + kanso::fs::kWireDevSize, &ino, kanso::fs::kWireInoSize);

	return B_OK;
}


/* node_ref support functions */
status_t
node_ref_flatten(char *buffer, size_t *size, const node_ref *ref)
{
	if (*size < kanso::fs::kWireRefSize)
		return B_BUFFER_OVERFLOW;

	int32 devWire = 0;
	if (!kanso::fs::dev_to_wire(ref->device, &devWire))
		return B_BAD_VALUE;
	int64 nodeWire = 0;
	kanso::fs::ino_to_wire(ref->node, &nodeWire);
	memcpy(buffer, &devWire, kanso::fs::kWireDevSize);
	memcpy(buffer + kanso::fs::kWireDevSize, &nodeWire, kanso::fs::kWireInoSize);
	// AddNodeRef sizes the buffer as sizeof(node_ref), which is wider than
	// the 12-byte wire form. Callers store *size.
	*size = kanso::fs::kWireRefSize;

	return B_OK;
}


status_t
node_ref_unflatten(node_ref *ref, const char *buffer, size_t size)
{
	if (size < kanso::fs::kWireRefSize) {
		*ref = node_ref();
		return B_BAD_VALUE;
	}

	int32 devWire = 0;
	int64 nodeWire = 0;
	memcpy(&devWire, buffer, kanso::fs::kWireDevSize);
	memcpy(&nodeWire, buffer + kanso::fs::kWireDevSize, kanso::fs::kWireInoSize);
	ref->device = kanso::fs::dev_from_wire(devWire);
	ref->node = kanso::fs::ino_from_wire(nodeWire);

	return B_OK;
}


status_t
node_ref_swap(char *buffer, size_t size)
{
	if (size < kanso::fs::kWireRefSize)
		return B_BAD_VALUE;

	int32 dev = 0;
	memcpy(&dev, buffer, kanso::fs::kWireDevSize);
	dev = B_SWAP_INT32(dev);
	memcpy(buffer, &dev, kanso::fs::kWireDevSize);

	int64 ino = 0;
	memcpy(&ino, buffer + kanso::fs::kWireDevSize, kanso::fs::kWireInoSize);
	ino = B_SWAP_INT64(ino);
	memcpy(buffer + kanso::fs::kWireDevSize, &ino, kanso::fs::kWireInoSize);

	return B_OK;
}

} // namespace BPrivate
