// B_REF_TYPE / B_NODE_REF_TYPE wire layout, and the native dev_t boundary.
// In memory, dev_t and ino_t are glibc's (unsigned 64-bit on x86-64).
// On the wire Haiku stores a packed int32 device and int64 inode, then a
// NUL-terminated name for entry_ref. MessageUtils and BPath flatten through
// these helpers so the two widths never mix.
#ifndef RENKU_FS_COMPAT_TYPES_H
#define RENKU_FS_COMPAT_TYPES_H

#include <stdint.h>
#include <sys/types.h>

#include <string>

namespace renku {
namespace fs {

constexpr size_t kWireDevSize = sizeof(int32_t);
constexpr size_t kWireInoSize = sizeof(int64_t);
constexpr size_t kWireRefSize = kWireDevSize + kWireInoSize;

// (dev_t)-1 is the in-memory "unset" sentinel (entry_ref, BVolume, BQuery).
// The wire form of that sentinel is int32 -1. A device id that does not fit
// in 32 bits cannot round-trip through B_REF_TYPE; dev_to_wire returns false.
inline bool
dev_to_wire(dev_t dev, int32_t* out)
{
	if (dev == static_cast<dev_t>(-1)) {
		*out = -1;
		return true;
	}
	if (dev > static_cast<dev_t>(UINT32_MAX))
		return false;
	*out = static_cast<int32_t>(static_cast<uint32_t>(dev));
	return true;
}

inline dev_t
dev_from_wire(int32_t wire)
{
	if (wire == -1)
		return static_cast<dev_t>(-1);
	return static_cast<dev_t>(static_cast<uint32_t>(wire));
}

inline void
ino_to_wire(ino_t ino, int64_t* out)
{
	*out = static_cast<int64_t>(ino);
}

inline ino_t
ino_from_wire(int64_t wire)
{
	return static_cast<ino_t>(wire);
}

// entry_ref directory path. Haiku's kernel turns any (device, inode) into
// a path. Linux can't without CAP_DAC_READ_SEARCH, so a process resolves
// only directories it has seen (path_cache.h). A ref sent to another process
// therefore carries the sender's path for its directory: after the name's
// NUL, the path and a NUL. A reader that stops at the name ignores the tail.
//
// ref_directory_path: the verified path this process has for (dev, dir),
// or false if it has none.
// learn_ref_directory: remember a received path, but only if lstat shows
// exactly that device and inode. A stale or bogus path is dropped.
bool ref_directory_path(dev_t dev, ino_t dir, std::string& path);
void learn_ref_directory(dev_t dev, ino_t dir, const char* path);

}  // namespace fs
}  // namespace renku

#endif  // RENKU_FS_COMPAT_TYPES_H
