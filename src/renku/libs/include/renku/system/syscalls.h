/*
 * Renku OS — syscalls.h stub
 * Declares _kern_* functions used by retained code.
 * These will be replaced by POSIX equivalents (TX-016/TX-017).
 */
#ifndef _SYSTEM_SYSCALLS_H
#define _SYSTEM_SYSCALLS_H

#include <SupportDefs.h>
#include <OS.h>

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

#ifdef __cplusplus
}
#endif

#endif /* _SYSTEM_SYSCALLS_H */
