/*
 * Kanso OS — config/KansoConfig.h compatibility shim
 * Hardcoded for x86-64 Linux. Replaces the upstream multi-arch header.
 * MIT License
 */
#ifndef _CONFIG_KANSO_CONFIG_H
#define _CONFIG_KANSO_CONFIG_H

#if !defined(__x86_64__)
#	error Kanso OS v1 targets x86-64 only
#endif

#define __KANSO_ARCH				x86_64
#define __KANSO_ARCH_ABI			"x86_64"
#define __KANSO_ARCH_X86_64			1
#define __KANSO_ARCH_BITS			64
#define __KANSO_ARCH_64_BIT			1
#define __KANSO_ARCH_PHYSICAL_BITS	64
#define __KANSO_ARCH_PHYSICAL_64_BIT 1
#define __KANSO_LITTLE_ENDIAN		1

#define __KANSO_ARCH_HEADER(header)				<arch/x86_64/header>
#define __KANSO_SUBDIR_ARCH_HEADER(subdir, header) \
	<subdir/arch/x86_64/header>

/* Upstream headers still spell these __HAIKU_. */
#define __HAIKU_ARCH					__KANSO_ARCH
#define __HAIKU_ARCH_ABI				__KANSO_ARCH_ABI
#define __HAIKU_ARCH_X86_64				__KANSO_ARCH_X86_64
#define __HAIKU_ARCH_BITS				__KANSO_ARCH_BITS
#define __HAIKU_ARCH_64_BIT				__KANSO_ARCH_64_BIT
#define __HAIKU_ARCH_PHYSICAL_BITS		__KANSO_ARCH_PHYSICAL_BITS
#define __HAIKU_ARCH_PHYSICAL_64_BIT	__KANSO_ARCH_PHYSICAL_64_BIT
#define __HAIKU_LITTLE_ENDIAN			__KANSO_LITTLE_ENDIAN
#define __HAIKU_ARCH_HEADER(header)		__KANSO_ARCH_HEADER(header)
#define __HAIKU_SUBDIR_ARCH_HEADER(subdir, header) \
	__KANSO_SUBDIR_ARCH_HEADER(subdir, header)

#endif	/* _CONFIG_KANSO_CONFIG_H */
