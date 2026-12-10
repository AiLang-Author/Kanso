#include <compat/sys/stat.h>

#include <string.h>

#include <sys/stat.h>

#ifndef st_crtime
#define st_crtime __glibc_reserved[0]
#endif

// stat_beos times are stat_beos_time { time_t tv_sec }, not Kanso's time_t
// fields. glibc's st_atime macro expands to st_atim.tv_sec, which is correct
// for both structs. st_crtime is the birth time _kern_read_stat stored in
// the spare long; stat_beos keeps it in st_crtim, so that assignment is
// spelled out (the macro must not be applied to stat_beos).

extern "C" void
convert_to_stat_beos(const struct stat* stat, struct stat_beos* beosStat)
{
	if (stat == nullptr || beosStat == nullptr)
		return;

	memset(beosStat, 0, sizeof(*beosStat));
	beosStat->st_dev = stat->st_dev;
	beosStat->st_ino = stat->st_ino;
	beosStat->st_mode = stat->st_mode;
	beosStat->st_nlink = stat->st_nlink;
	beosStat->st_uid = stat->st_uid;
	beosStat->st_gid = stat->st_gid;
	beosStat->st_size = stat->st_size;
	beosStat->st_rdev = stat->st_rdev;
	beosStat->st_blksize = stat->st_blksize;
	beosStat->st_atim.tv_sec = stat->st_atim.tv_sec;
	beosStat->st_mtim.tv_sec = stat->st_mtim.tv_sec;
	beosStat->st_ctim.tv_sec = stat->st_ctim.tv_sec;
	beosStat->st_crtim.tv_sec = stat->st_crtime;
}

extern "C" void
convert_from_stat_beos(const struct stat_beos* beosStat, struct stat* stat)
{
	if (stat == nullptr || beosStat == nullptr)
		return;

	memset(stat, 0, sizeof(*stat));
	stat->st_dev = beosStat->st_dev;
	stat->st_ino = beosStat->st_ino;
	stat->st_mode = beosStat->st_mode;
	stat->st_nlink = beosStat->st_nlink;
	stat->st_uid = beosStat->st_uid;
	stat->st_gid = beosStat->st_gid;
	stat->st_size = beosStat->st_size;
	stat->st_rdev = beosStat->st_rdev;
	stat->st_blksize = beosStat->st_blksize;
	stat->st_atim.tv_sec = beosStat->st_atim.tv_sec;
	stat->st_mtim.tv_sec = beosStat->st_mtim.tv_sec;
	stat->st_ctim.tv_sec = beosStat->st_ctim.tv_sec;
	stat->st_crtime = beosStat->st_crtim.tv_sec;
}
