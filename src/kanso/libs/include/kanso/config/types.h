/*
 * Kanso OS — config/types.h compatibility shim
 * Fixed-width types for x86-64 Linux. No BeOS compat types.
 * MIT License
 */
#ifndef _CONFIG_TYPES_H
#define _CONFIG_TYPES_H

#include <config/KansoConfig.h>

typedef signed char			__kanso_std_int8;
typedef unsigned char		__kanso_std_uint8;
typedef signed short		__kanso_std_int16;
typedef unsigned short		__kanso_std_uint16;
typedef signed int			__kanso_std_int32;
typedef unsigned int		__kanso_std_uint32;
typedef signed long			__kanso_std_int64;
typedef unsigned long		__kanso_std_uint64;

typedef __kanso_std_int8	__kanso_int8;
typedef __kanso_std_uint8	__kanso_uint8;
typedef __kanso_std_int16	__kanso_int16;
typedef __kanso_std_uint16	__kanso_uint16;
typedef __kanso_std_int32	__kanso_int32;
typedef __kanso_std_uint32	__kanso_uint32;
typedef __kanso_std_int64	__kanso_int64;
typedef __kanso_std_uint64	__kanso_uint64;

typedef signed long int		__kanso_saddr_t;
typedef unsigned long int	__kanso_addr_t;
typedef __kanso_int64		__kanso_phys_saddr_t;
typedef __kanso_uint64		__kanso_phys_addr_t;

#define __KANSO_SADDR_MAX		(0x7FFFFFFFFFFFFFFFLL)
#define __KANSO_ADDR_MAX		(0xFFFFFFFFFFFFFFFFULL)
#define __KANSO_SADDR_MIN		(-__KANSO_SADDR_MAX-1)
#define __KANSO_PHYS_SADDR_MAX	(0x7FFFFFFFFFFFFFFFLL)
#define __KANSO_PHYS_ADDR_MAX	(0xFFFFFFFFFFFFFFFFULL)
#define __KANSO_PHYS_SADDR_MIN	(-__KANSO_SADDR_MAX-1)

#define __KANSO_STD_PRI_PREFIX_32	""
#define __KANSO_STD_PRI_PREFIX_64	"l"
#define __KANSO_PRI_PREFIX_32		""
#define __KANSO_PRI_PREFIX_64		"l"
#define __KANSO_PRI_PREFIX_ADDR		"l"
#define __KANSO_PRI_PREFIX_PHYS_ADDR __KANSO_PRI_PREFIX_64

typedef __kanso_addr_t					__kanso_generic_addr_t;
#define __KANSO_GENERIC_ADDR_MAX		__KANSO_ADDR_MAX
#define __KANSO_PRI_PREFIX_GENERIC_ADDR __KANSO_PRI_PREFIX_ADDR

/* Upstream headers still spell these __haiku_ / __HAIKU_. */
typedef __kanso_std_int8			__haiku_std_int8;
typedef __kanso_std_uint8			__haiku_std_uint8;
typedef __kanso_std_int16			__haiku_std_int16;
typedef __kanso_std_uint16			__haiku_std_uint16;
typedef __kanso_std_int32			__haiku_std_int32;
typedef __kanso_std_uint32			__haiku_std_uint32;
typedef __kanso_std_int64			__haiku_std_int64;
typedef __kanso_std_uint64			__haiku_std_uint64;
typedef __kanso_int8				__haiku_int8;
typedef __kanso_uint8				__haiku_uint8;
typedef __kanso_int16				__haiku_int16;
typedef __kanso_uint16				__haiku_uint16;
typedef __kanso_int32				__haiku_int32;
typedef __kanso_uint32				__haiku_uint32;
typedef __kanso_int64				__haiku_int64;
typedef __kanso_uint64				__haiku_uint64;
typedef __kanso_saddr_t				__haiku_saddr_t;
typedef __kanso_addr_t				__haiku_addr_t;
typedef __kanso_phys_saddr_t		__haiku_phys_saddr_t;
typedef __kanso_phys_addr_t			__haiku_phys_addr_t;
typedef __kanso_generic_addr_t		__haiku_generic_addr_t;

#define __HAIKU_SADDR_MAX					__KANSO_SADDR_MAX
#define __HAIKU_ADDR_MAX					__KANSO_ADDR_MAX
#define __HAIKU_SADDR_MIN					__KANSO_SADDR_MIN
#define __HAIKU_PHYS_SADDR_MAX				__KANSO_PHYS_SADDR_MAX
#define __HAIKU_PHYS_ADDR_MAX				__KANSO_PHYS_ADDR_MAX
#define __HAIKU_PHYS_SADDR_MIN				__KANSO_PHYS_SADDR_MIN
#define __HAIKU_STD_PRI_PREFIX_32			__KANSO_STD_PRI_PREFIX_32
#define __HAIKU_STD_PRI_PREFIX_64			__KANSO_STD_PRI_PREFIX_64
#define __HAIKU_PRI_PREFIX_32				__KANSO_PRI_PREFIX_32
#define __HAIKU_PRI_PREFIX_64				__KANSO_PRI_PREFIX_64
#define __HAIKU_PRI_PREFIX_ADDR				__KANSO_PRI_PREFIX_ADDR
#define __HAIKU_PRI_PREFIX_PHYS_ADDR		__KANSO_PRI_PREFIX_PHYS_ADDR
#define __HAIKU_GENERIC_ADDR_MAX			__KANSO_GENERIC_ADDR_MAX
#define __HAIKU_PRI_PREFIX_GENERIC_ADDR		__KANSO_PRI_PREFIX_GENERIC_ADDR

#endif	/* _CONFIG_TYPES_H */
