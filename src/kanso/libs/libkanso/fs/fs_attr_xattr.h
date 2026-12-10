// Port of Kanso's build-libroot fs_attr_xattr.h.
// Attribute bytes on disk are documented in docs/plan/FILESYSTEM_LAYOUT.md.
#ifndef KANSO_FS_ATTR_XATTR_H
#define KANSO_FS_ATTR_XATTR_H

#include <stddef.h>

namespace kanso {
namespace fs {

// Every Kanso attribute is one Linux xattr in this namespace.
inline constexpr char kAttributeNamespace[] = "user.kanso.";
inline constexpr int kAttributeNamespaceLen = 11;

// Payload cap from the build libroot. The filesystem may reject less
// (ext4 is often 4KiB) and that error is propagated, not truncated.
inline constexpr size_t kMaxAttributeLength = 10240 * 4;
inline constexpr size_t kMaxAttributeListingLength = 10240;

// Linux XATTR_NAME_MAX, including the "user.kanso." prefix.
inline constexpr size_t kXattrNameMax = 255;

}  // namespace fs
}  // namespace kanso

#endif  // KANSO_FS_ATTR_XATTR_H
