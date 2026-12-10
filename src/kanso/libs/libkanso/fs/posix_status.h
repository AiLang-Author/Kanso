// status_t from a glibc errno. Replaces the build-libroot host↔Kanso errno
// maps (errors.cpp): RT-013 already defines the POSIX-equivalent codes as
// -errno, so B_FROM_POSIX_ERROR is the whole conversion.
#ifndef KANSO_FS_POSIX_STATUS_H
#define KANSO_FS_POSIX_STATUS_H

#include <errno.h>

#include <OS.h>
#include <Errors.h>

namespace kanso {
namespace fs {

inline status_t
posix_status(int error = errno)
{
	if (error < 0)
		error = -error;
	return error == 0 ? B_OK : B_FROM_POSIX_ERROR(error);
}

// Public fs_* wrappers (fs_read_attr and the like) are still the Kanso
// libroot shape: -1 and a positive errno. Kits then apply B_FROM_POSIX_ERROR.
inline int
fail_errno(status_t status)
{
	errno = kanso_to_errno(status);
	return -1;
}

}  // namespace fs
}  // namespace kanso

#endif  // KANSO_FS_POSIX_STATUS_H
