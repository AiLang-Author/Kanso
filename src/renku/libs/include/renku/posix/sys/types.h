/*
 * Renku OS — sys/types.h overlay
 * Haiku's storage kit treats dev_t as int32 and ino_t as int64.
 * glibc uses unsigned long for both. Rename the glibc typedefs, then
 * publish the Haiku widths. Other POSIX types stay glibc's.
 */
#ifndef _RENKU_SYS_TYPES_H
#define _RENKU_SYS_TYPES_H

#define dev_t __renku_glibc_dev_t
#define ino_t __renku_glibc_ino_t
#include_next <sys/types.h>
#undef dev_t
#undef ino_t

#include <config/types.h>

typedef __haiku_int32	dev_t;
typedef __haiku_int64	ino_t;

#endif /* _RENKU_SYS_TYPES_H */
