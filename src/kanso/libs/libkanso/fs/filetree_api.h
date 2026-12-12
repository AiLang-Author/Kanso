// FileTree linkage published by FileTreeAPI_Init in FileTreeExports.ailang.
// Twenty-nine function pointers, declaration order, 8 bytes each on x86-64.
// AILang Integer and Address are 64-bit and use the System V register order.
// FileTreeAPIState.api holds the pool. Cast that pointer to struct FileTreeAPI.
//
// Result-returning calls (ListDir, GetInfo, ListAttrs, Query, QueryPredicate,
// PackageFiles) return a PG result handle. Free it with PG_DestroyResult.
// 0 is an error. CreateFile writes the caller's bytes and generates the UUID.
// CreateDir and CreateFile take owner_role. NULL inherits the parent.
// ReadFile copies blob bytes into buf. UpdateFile replaces those bytes.
// GetAttr and StatAttr store type and size with an 8-byte write.
// ActivatePackage takes an AILang array of Hash entries, not a C array.

#ifndef FILETREE_API_H
#define FILETREE_API_H

#include <stdint.h>

struct FileTreeAPI {
    int64_t (*PG_Connect)(const char* host, int64_t port,
                          const char* dbname, const char* user, const char* pass);
    int64_t (*PG_Disconnect)(int64_t conn);
    int64_t (*FileTree_Resolve)(int64_t conn, const char* path);
    int64_t (*FileTree_ListDir)(int64_t conn, int64_t parent_id);
    int64_t (*FileTree_CreateDir)(int64_t conn, int64_t parent_id, const char* name,
                                  const char* owner_role);
    int64_t (*FileTree_CreateFile)(int64_t conn, int64_t parent_id, const char* name,
                                   const void* data, int64_t size, const char* owner_role);
    int64_t (*FileTree_ReadFile)(int64_t conn, int64_t file_id,
                                 void* buf, int64_t max);
    int64_t (*FileTree_GetInfo)(int64_t conn, int64_t file_id);
    int64_t (*FileTree_Delete)(int64_t conn, int64_t file_id);
    int64_t (*FileTree_Move)(int64_t conn, int64_t file_id,
                             int64_t new_parent, const char* new_name);
    int64_t (*FileTree_UpdateFile)(int64_t conn, int64_t file_id,
                                   const void* data, int64_t size);
    int64_t (*FileTree_SetAttr)(int64_t conn, int64_t file_id, const char* name,
                                int64_t type_code, const void* value, int64_t value_len);
    int64_t (*FileTree_GetAttr)(int64_t conn, int64_t file_id, const char* name,
                                void* buf, int64_t max, int64_t* type_out);
    int64_t (*FileTree_StatAttr)(int64_t conn, int64_t file_id, const char* name,
                                 int64_t* type_out, int64_t* size_out);
    int64_t (*FileTree_ListAttrs)(int64_t conn, int64_t file_id);
    int64_t (*FileTree_RemoveAttr)(int64_t conn, int64_t file_id, const char* name);
    int64_t (*FileTree_CopyAttrs)(int64_t conn, int64_t src_file_id, int64_t dst_file_id);
    int64_t (*FileTree_Query)(int64_t conn, const char* attr_name,
                              const char* attr_value, int64_t parent_id);
    int64_t (*FileTree_QueryPredicate)(int64_t conn, const char* attr_name,
                                       const char* op, const char* value,
                                       int64_t value_len, int64_t parent_id);
    int64_t (*FileTree_CreateIndex)(int64_t conn, const char* attr_name, int64_t type_code);
    int64_t (*FileTree_RemoveIndex)(int64_t conn, const char* attr_name);
    int64_t (*FileTree_StatIndex)(int64_t conn, const char* attr_name);
    int64_t (*FileTree_BeginTransaction)(int64_t conn);
    int64_t (*FileTree_Commit)(int64_t conn);
    int64_t (*FileTree_Rollback)(int64_t conn);
    int64_t (*FileTree_ActivatePackage)(int64_t conn, const char* package_name,
                                        int64_t file_entries, int64_t entry_count);
    int64_t (*FileTree_DeactivatePackage)(int64_t conn, const char* package_name);
    int64_t (*FileTree_PackageFiles)(int64_t conn, const char* package_name);
    int64_t (*PG_DestroyResult)(int64_t result);
};

#if defined(__cplusplus)
static_assert(sizeof(FileTreeAPI) == 232, "FileTreeAPI must be 29 pointers");
#else
_Static_assert(sizeof(struct FileTreeAPI) == 232, "FileTreeAPI must be 29 pointers");
#endif

#endif
