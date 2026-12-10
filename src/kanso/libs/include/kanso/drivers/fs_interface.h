/*
 * Kanso OS — fs_interface.h stub
 * The Kanso header pulls the kernel file-system module API (Select.h
 * is separate; module.h and disk_device_manager.h are not). The storage
 * kit only needs the stat/fs-info flags below.
 */
#ifndef _FS_INTERFACE_H
#define _FS_INTERFACE_H

#include <OS.h>
#include <sys/uio.h>

#define B_STAT_SIZE_INSECURE	0x2000
#define FS_WRITE_FSINFO_NAME	0x0001

struct file_io_vec {
	off_t	offset;
	off_t	length;
};

#endif /* _FS_INTERFACE_H */
