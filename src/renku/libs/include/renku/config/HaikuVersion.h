/*
 * Renku OS — config/HaikuVersion.h compatibility shim
 * Reports as Haiku API compatible, GCC 4+ ABI.
 * MIT License
 */
#ifndef _CONFIG_HAIKU_VERSION_H
#define _CONFIG_HAIKU_VERSION_H

#include <config/HaikuConfig.h>

#define B_BEOS_VERSION_4			0x0400
#define B_BEOS_VERSION_4_5			0x0450
#define B_BEOS_VERSION_5			0x0500
#define B_BEOS_VERSION				B_BEOS_VERSION_5
#define B_BEOS_VERSION_MAUI			B_BEOS_VERSION_5

#define B_HAIKU_VERSION_BEOS		0x00000001
#define B_HAIKU_VERSION_1_BETA_5	0x00000900
#define B_HAIKU_VERSION_1			0x00010000
#define B_HAIKU_VERSION				B_HAIKU_VERSION_1

#define B_HAIKU_ABI_MAJOR			0xffff0000
#define B_HAIKU_ABI_GCC_2			0x00020000
#define B_HAIKU_ABI_GCC_4			0x00040000
#define B_HAIKU_ABI					B_HAIKU_ABI_GCC_4
#define B_HAIKU_ABI_NAME			__HAIKU_ARCH_ABI

#define B_HAIKU_BITS				64
#define B_HAIKU_PHYSICAL_BITS		64
#define B_HAIKU_64_BIT				1

#endif	/* _CONFIG_HAIKU_VERSION_H */
