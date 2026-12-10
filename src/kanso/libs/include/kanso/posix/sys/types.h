/*
 * Kanso OS — sys/types.h
 * dev_t and ino_t are glibc's native types (unsigned 64-bit on x86-64).
 * The old int32 dev_t overlay disagreed with struct stat and with node_ref
 * across translation units. Kanso's 32-bit device id lives only on the
 * B_REF_TYPE wire; see libkanso/fs/compat_types.h.
 */
#ifndef _KANSO_SYS_TYPES_H
#define _KANSO_SYS_TYPES_H

#include_next <sys/types.h>

#endif /* _KANSO_SYS_TYPES_H */
