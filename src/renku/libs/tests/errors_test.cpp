// RT-013 acceptance: Haiku status codes and glibc errno agree.
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include <SupportDefs.h>

static_assert(ENOENT == 2, "E* must be glibc's values, not Haiku's");
static_assert(EINVAL == 22, "E* must be glibc's values, not Haiku's");
static_assert(B_ENTRY_NOT_FOUND == -ENOENT, "mapped code must be -errno");
static_assert(B_NO_MEMORY == -ENOMEM, "mapped code must be -errno");
static_assert(B_BAD_VALUE == -EINVAL, "mapped code must be -errno");
static_assert(B_NOT_SUPPORTED == -EOPNOTSUPP, "mapped code must be -errno");
static_assert(B_OK == 0, "B_OK must be 0");
static_assert(B_BAD_INDEX < -B_RENKU_MAX_ERRNO, "Haiku-only codes stay outside the errno range");
static_assert(B_ERRORS_END < -B_RENKU_MAX_ERRNO, "Haiku code ranges stay below the errno range");

static int failures = 0;

#define CHECK(cond) \
	do { \
		if (!(cond)) { \
			fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
			failures++; \
		} \
	} while (0)

int
main()
{
	// Round trips required by RT-013.
	CHECK(errno_to_haiku(ENOMEM) == B_NO_MEMORY);
	CHECK(haiku_to_errno(B_NO_MEMORY) == ENOMEM);
	CHECK(errno_to_haiku(0) == B_OK);
	CHECK(haiku_to_errno(B_OK) == 0);

	const int mapped[] = { ENOENT, EINVAL, EACCES, EIO, EEXIST, ENOTDIR,
		EISDIR, ENOTEMPTY, ENOSPC, EROFS, EMFILE, EXDEV, ELOOP, EPIPE,
		EINTR, EAGAIN, ETIMEDOUT, EBUSY, EFAULT, ENOEXEC, EBADF, EPERM,
		ENAMETOOLONG, EOVERFLOW, ENODEV };
	for (int e : mapped)
		CHECK(haiku_to_errno(errno_to_haiku(e)) == e);

	// A real failing syscall must produce the Haiku code callers compare against.
	errno = 0;
	CHECK(fopen("/nonexistent/renku/errors_test", "r") == NULL);
	CHECK(B_FROM_POSIX_ERROR(errno) == B_ENTRY_NOT_FOUND);

	// Haiku-only codes map to a sensible errno, never to 0 or garbage.
	CHECK(haiku_to_errno(B_NAME_NOT_FOUND) == ENOENT);
	CHECK(haiku_to_errno(B_BAD_INDEX) == EINVAL);
	CHECK(haiku_to_errno(B_MEDIA_BAD_NODE) == EIO);

	// Positive/negative helpers leave Haiku-only codes alone.
	CHECK(B_TO_POSITIVE_ERROR(B_ENTRY_NOT_FOUND) == ENOENT);
	CHECK(B_TO_NEGATIVE_ERROR(ENOENT) == B_ENTRY_NOT_FOUND);
	CHECK(B_TO_POSITIVE_ERROR(B_BAD_INDEX) == B_BAD_INDEX);

	if (failures == 0)
		printf("errors_test: all checks passed\n");
	return failures == 0 ? 0 : 1;
}
