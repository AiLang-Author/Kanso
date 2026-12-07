/*
 * Renku OS — sys/types.h
 * dev_t and ino_t are glibc's native types (unsigned 64-bit on x86-64).
 * The old int32 dev_t overlay disagreed with struct stat and with node_ref
 * across translation units. Haiku's 32-bit device id lives only on the
 * B_REF_TYPE wire; see librenku/fs/compat_types.h.
 */
#ifndef _RENKU_SYS_TYPES_H
#define _RENKU_SYS_TYPES_H

#include_next <sys/types.h>

#endif /* _RENKU_SYS_TYPES_H */
