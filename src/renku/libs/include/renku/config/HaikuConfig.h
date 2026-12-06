/*
 * Renku OS — config/HaikuConfig.h compatibility shim
 * Hardcoded for x86-64 Linux. Replaces Haiku's multi-arch detection.
 * MIT License
 */
#ifndef _CONFIG_HAIKU_CONFIG_H
#define _CONFIG_HAIKU_CONFIG_H

#if !defined(__x86_64__)
#	error Renku OS v1 targets x86-64 only
#endif

#define __HAIKU_ARCH				x86_64
#define __HAIKU_ARCH_ABI			"x86_64"
#define __HAIKU_ARCH_X86_64			1
#define __HAIKU_ARCH_BITS			64
#define __HAIKU_ARCH_64_BIT			1
#define __HAIKU_ARCH_PHYSICAL_BITS	64
#define __HAIKU_ARCH_PHYSICAL_64_BIT 1
#define __HAIKU_LITTLE_ENDIAN		1

#define __HAIKU_ARCH_HEADER(header)				<arch/x86_64/header>
#define __HAIKU_SUBDIR_ARCH_HEADER(subdir, header) \
	<subdir/arch/x86_64/header>

#endif	/* _CONFIG_HAIKU_CONFIG_H */
