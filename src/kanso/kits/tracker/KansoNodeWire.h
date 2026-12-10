#ifndef KANSO_NODE_WIRE_H
#define KANSO_NODE_WIRE_H

#include <Message.h>

// Node-monitor and clipboard fields are a packed int32 device and int64
// inode. glibc dev_t and ino_t are wider. Wire -1 is the unset device,
// which stays (dev_t)-1 in memory.

inline dev_t
KansoDeviceFromWire(int32 wire)
{
	if (wire == -1)
		return static_cast<dev_t>(-1);
	return static_cast<dev_t>(static_cast<uint32>(wire));
}

inline ino_t
KansoInodeFromWire(int64 wire)
{
	return static_cast<ino_t>(wire);
}

inline status_t
KansoReadDevice(const BMessage* message, const char* name, dev_t* out)
{
	int32 wire = 0;
	status_t result = message->FindInt32(name, &wire);
	if (result != B_OK)
		return result;
	*out = KansoDeviceFromWire(wire);
	return B_OK;
}

inline status_t
KansoReadInode(const BMessage* message, const char* name, ino_t* out)
{
	int64 wire = 0;
	status_t result = message->FindInt64(name, &wire);
	if (result != B_OK)
		return result;
	*out = KansoInodeFromWire(wire);
	return B_OK;
}

#endif
