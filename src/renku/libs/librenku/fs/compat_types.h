// B_REF_TYPE / B_NODE_REF_TYPE wire layout, and the native dev_t boundary.
// In memory, dev_t and ino_t are glibc's (unsigned 64-bit on x86-64).
// On the wire Haiku stores a packed int32 device and int64 inode, then a
// NUL-terminated name for entry_ref. MessageUtils and BPath flatten through
// these helpers so the two widths never mix.
#ifndef RENKU_FS_COMPAT_TYPES_H
#define RENKU_FS_COMPAT_TYPES_H

#include <stdint.h>
#include <sys/types.h>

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

}  // namespace fs
}  // namespace renku

#endif  // RENKU_FS_COMPAT_TYPES_H
