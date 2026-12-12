// Capability linkage published by CapAPI_Init in CapabilitiesExports.ailang.
// Four function pointers, declaration order, 8 bytes each on x86-64.
// AILang Integer and Address are 64-bit and use the System V register order.
// CapAPIState.api holds the pool. Cast that pointer to struct CapabilitiesAPI.
//
// Cap_Check returns 1 or 0. Cap_List returns a PG result handle.
// Free that handle with PG_DestroyResult. 0 is an error.
// Cap_Grant and Cap_Revoke return 1 on success and 0 on error.

#ifndef CAPABILITIES_API_H
#define CAPABILITIES_API_H

#include <stdint.h>

struct CapabilitiesAPI {
    int64_t (*Cap_Grant)(int64_t conn, const char* principal,
                         const char* object_kind, const char* object,
                         const char* verb);
    int64_t (*Cap_Revoke)(int64_t conn, const char* principal,
                          const char* object_kind, const char* object,
                          const char* verb);
    int64_t (*Cap_Check)(int64_t conn, const char* principal,
                         const char* object_kind, const char* object,
                         const char* verb);
    int64_t (*Cap_List)(int64_t conn, const char* principal);
};

#if defined(__cplusplus)
static_assert(sizeof(CapabilitiesAPI) == 32, "CapabilitiesAPI must be 4 pointers");
#else
_Static_assert(sizeof(struct CapabilitiesAPI) == 32, "CapabilitiesAPI must be 4 pointers");
#endif

#endif
