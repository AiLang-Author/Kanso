/*
 * Renku OS — config/types.h compatibility shim
 * Fixed-width types for x86-64 Linux. No BeOS compat types.
 * MIT License
 */
#ifndef _CONFIG_TYPES_H
#define _CONFIG_TYPES_H

#include <config/HaikuConfig.h>

typedef signed char			__haiku_std_int8;
typedef unsigned char		__haiku_std_uint8;
typedef signed short		__haiku_std_int16;
typedef unsigned short		__haiku_std_uint16;
typedef signed int			__haiku_std_int32;
typedef unsigned int		__haiku_std_uint32;
typedef signed long			__haiku_std_int64;
typedef unsigned long		__haiku_std_uint64;

typedef __haiku_std_int8	__haiku_int8;
typedef __haiku_std_uint8	__haiku_uint8;
typedef __haiku_std_int16	__haiku_int16;
typedef __haiku_std_uint16	__haiku_uint16;
typedef __haiku_std_int32	__haiku_int32;
typedef __haiku_std_uint32	__haiku_uint32;
typedef __haiku_std_int64	__haiku_int64;
typedef __haiku_std_uint64	__haiku_uint64;

typedef signed long int		__haiku_saddr_t;
typedef unsigned long int	__haiku_addr_t;
typedef __haiku_int64		__haiku_phys_saddr_t;
typedef __haiku_uint64		__haiku_phys_addr_t;

#define __HAIKU_SADDR_MAX		(0x7FFFFFFFFFFFFFFFLL)
#define __HAIKU_ADDR_MAX		(0xFFFFFFFFFFFFFFFFULL)
#define __HAIKU_SADDR_MIN		(-__HAIKU_SADDR_MAX-1)
#define __HAIKU_PHYS_SADDR_MAX	(0x7FFFFFFFFFFFFFFFLL)
#define __HAIKU_PHYS_ADDR_MAX	(0xFFFFFFFFFFFFFFFFULL)
#define __HAIKU_PHYS_SADDR_MIN	(-__HAIKU_SADDR_MAX-1)

#define __HAIKU_STD_PRI_PREFIX_32	""
#define __HAIKU_STD_PRI_PREFIX_64	"l"
#define __HAIKU_PRI_PREFIX_32		""
#define __HAIKU_PRI_PREFIX_64		"l"
#define __HAIKU_PRI_PREFIX_ADDR		"l"
#define __HAIKU_PRI_PREFIX_PHYS_ADDR __HAIKU_PRI_PREFIX_64

typedef __haiku_addr_t					__haiku_generic_addr_t;
#define __HAIKU_GENERIC_ADDR_MAX		__HAIKU_ADDR_MAX
#define __HAIKU_PRI_PREFIX_GENERIC_ADDR __HAIKU_PRI_PREFIX_ADDR

#endif	/* _CONFIG_TYPES_H */
