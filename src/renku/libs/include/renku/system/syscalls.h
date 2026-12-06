/*
 * Renku OS — syscalls.h stub
 * Declares _kern_* functions used by retained code.
 * These will be replaced by POSIX equivalents (TX-016/TX-017).
 */
#ifndef _SYSTEM_SYSCALLS_H
#define _SYSTEM_SYSCALLS_H

#include <SupportDefs.h>
#include <OS.h>
#include <stdbool.h>

struct stat;
struct dirent;
struct fs_info;

#ifdef __cplusplus
extern "C" {
#endif

extern status_t _kern_reserve_address_range(addr_t* address, uint32 addressSpec,
                    size_t size);
extern area_id  _kern_transfer_area(area_id area, void** _address,
                    uint32 addressSpec, team_id target);
extern status_t _kern_set_area_protection(area_id area, uint32 newProtection);
extern area_id  _kern_create_area(const char* name, void** address,
                    uint32 addressSpec, size_t size, uint32 lock,
                    uint32 protection);
extern status_t _kern_delete_area(area_id area);
extern area_id  _kern_area_for(void* address);
extern status_t _kern_get_area_info(area_id id, area_info* info);

extern port_id  _kern_create_port(int32 capacity, const char* name);
extern status_t _kern_close_port(port_id port);
extern status_t _kern_delete_port(port_id port);
extern ssize_t  _kern_writev_port_etc(port_id port, int32 code,
                    const void* buffer, size_t bufferSize,
                    uint32 flags, bigtime_t timeout);
extern ssize_t  _kern_read_port_etc(port_id port, int32* code,
                    void* buffer, size_t bufferSize,
                    uint32 flags, bigtime_t timeout);
extern ssize_t  _kern_port_buffer_size_etc(port_id port, uint32 flags,
                    bigtime_t timeout);
extern int32    _kern_port_count(port_id port);

extern status_t _kern_register_messaging_service(sem_id lockSem,
                    sem_id counterSem);
extern status_t _kern_unregister_messaging_service();

/* VFS — POSIX replacements land with the storage kit runtime. */
extern int       _kern_open(int fd, const char* path, int openMode, int perms);
extern int       _kern_open_entry_ref(dev_t device, ino_t inode,
                    const char* name, int openMode, int perms);
extern int       _kern_open_dir(int fd, const char* path);
extern int       _kern_open_dir_entry_ref(dev_t device, ino_t inode,
                    const char* name);
extern int       _kern_open_parent_dir(int fd, char* name, size_t nameLength);
extern int       _kern_open_attr_dir(int fd, const char* path,
                    bool traverseLeafLink);
extern int       _kern_open_query(dev_t device, const char* query,
                    size_t queryLength, uint32 flags, port_id port,
                    int32 token);
extern status_t  _kern_close(int fd);
extern int       _kern_dup(int fd);
extern status_t  _kern_fsync(int fd, bool dataOnly);
extern off_t     _kern_seek(int fd, off_t pos, int seekType);
extern ssize_t   _kern_read(int fd, off_t pos, void* buffer, size_t bufferSize);
extern ssize_t   _kern_write(int fd, off_t pos, const void* buffer,
                    size_t bufferSize);
extern ssize_t   _kern_read_dir(int fd, struct dirent* buffer,
                    size_t bufferSize, uint32 maxCount);
extern status_t  _kern_rewind_dir(int fd);
extern status_t  _kern_read_stat(int fd, const char* path, bool traverseLink,
                    struct stat* stat, size_t statSize);
extern status_t  _kern_write_stat(int fd, const char* path, bool traverseLink,
                    const struct stat* stat, size_t statSize, int statMask);
extern status_t  _kern_read_link(int fd, const char* path, char* buffer,
                    size_t* _bufferSize);
extern status_t  _kern_create_symlink(int fd, const char* path,
                    const char* toPath, int mode);
extern status_t  _kern_create_dir(int fd, const char* path, int perms);
extern status_t  _kern_remove_dir(int fd, const char* path);
extern status_t  _kern_unlink(int fd, const char* path);
extern status_t  _kern_rename(int oldDir, const char* oldpath, int newDir,
                    const char* newpath);
extern status_t  _kern_remove_attr(int fd, const char* name);
extern status_t  _kern_rename_attr(int fromFile, const char* fromName,
                    int toFile, const char* toName);
extern status_t  _kern_lock_node(int fd);
extern status_t  _kern_unlock_node(int fd);
extern status_t  _kern_entry_ref_to_path(dev_t device, ino_t inode,
                    const char* leaf, char* userPath, size_t pathLength);
extern status_t  _kern_write_fs_info(dev_t device, const struct fs_info* info,
                    int mask);
extern status_t  _kern_start_watching(dev_t device, ino_t node, uint32 flags,
                    port_id port, uint32 token);
extern status_t  _kern_stop_watching(dev_t device, ino_t node, port_id port,
                    uint32 token);
extern status_t  _kern_stop_notifying(port_id port, uint32 token);

#ifdef __cplusplus
}
#endif

#endif /* _SYSTEM_SYSCALLS_H */
