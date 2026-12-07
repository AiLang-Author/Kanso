// Volumes from /proc/self/mountinfo + statvfs.
// dev_t is the mount point's st_dev (glibc's encoding), not the raw
// major:minor field, when the two differ. next_dev / dev_for_path return
// (dev_t)-1 on failure and set errno, because dev_t is unsigned.
#include "fs/posix_status.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <sys/sysmacros.h>

#include <algorithm>
#include <mutex>
#include <string>
#include <vector>

#include <OS.h>
#include <StorageDefs.h>
#include <fs_info.h>
#include <syscalls.h>

namespace renku {
namespace fs {

static std::mutex gMountLock;

struct Mount {
	dev_t dev = 0;
	ino_t root = 0;
	unsigned major = 0;
	unsigned minor = 0;
	std::string point;
	std::string source;
	std::string fstype;
	std::string options;
};

static bool
has_token(const std::string& csv, const char* token)
{
	size_t start = 0;
	while (start <= csv.size()) {
		size_t comma = csv.find(',', start);
		size_t end = comma == std::string::npos ? csv.size() : comma;
		if (csv.compare(start, end - start, token) == 0)
			return true;
		if (comma == std::string::npos)
			break;
		start = comma + 1;
	}
	return false;
}

// Split on spaces and decode mountinfo's octal escapes (\040).
static std::vector<std::string>
split_fields(const std::string& text)
{
	std::vector<std::string> fields;
	std::string current;
	for (size_t i = 0; i < text.size(); i++) {
		if (text[i] == '\\' && i + 3 < text.size()
			&& text[i + 1] >= '0' && text[i + 1] <= '7'
			&& text[i + 2] >= '0' && text[i + 2] <= '7'
			&& text[i + 3] >= '0' && text[i + 3] <= '7') {
			int value = (text[i + 1] - '0') * 64
				+ (text[i + 2] - '0') * 8
				+ (text[i + 3] - '0');
			current.push_back(static_cast<char>(value));
			i += 3;
		} else if (text[i] == ' ') {
			if (!current.empty()) {
				fields.push_back(current);
				current.clear();
			}
		} else {
			current.push_back(text[i]);
		}
	}
	if (!current.empty())
		fields.push_back(current);
	return fields;
}

static bool
is_one_of(const std::string& fstype, const char* const* names)
{
	for (int i = 0; names[i] != nullptr; i++) {
		if (fstype == names[i])
			return true;
	}
	return false;
}

static bool
is_nonpersistent(const std::string& fstype)
{
	static const char* names[] = {
		"tmpfs", "devtmpfs", "ramfs", "hugetlbfs", "proc", "sysfs",
		"cgroup", "cgroup2", "debugfs", "tracefs", "securityfs", "pstore",
		"bpf", "fusectl", "configfs", "devpts", "autofs", "binfmt_misc",
		"nsfs", "mqueue", "functionfs", "selinuxfs", "efivarfs", nullptr
	};
	return is_one_of(fstype, names);
}

static bool
supports_node_monitor(const std::string& fstype)
{
	// proc/sysfs and friends do not produce useful inotify events.
	// tmpfs and the disk/network filesystems do (network delivery is lossy;
	// the flag still means the local kernel accepts a watch).
	static const char* names[] = {
		"proc", "sysfs", "cgroup", "cgroup2", "debugfs", "tracefs",
		"securityfs", "pstore", "bpf", "fusectl", "configfs", "devpts",
		"autofs", "binfmt_misc", "nsfs", "mqueue", "functionfs",
		"selinuxfs", "efivarfs", nullptr
	};
	return !is_one_of(fstype, names);
}

static bool
has_user_xattr(const std::string& fstype)
{
	static const char* names[] = {
		"ext2", "ext3", "ext4", "btrfs", "xfs", "tmpfs", "zfs",
		"bcachefs", "f2fs", "jfs", "reiserfs", "overlay", nullptr
	};
	return is_one_of(fstype, names);
}

static void
copy_field(char* dest, size_t size, const std::string& src)
{
	if (size == 0)
		return;
	size_t length = src.size();
	if (length >= size)
		length = size - 1;
	memcpy(dest, src.data(), length);
	dest[length] = '\0';
}

static std::string
volume_name(const std::string& point)
{
	if (point.empty() || point == "/")
		return "Root";
	std::string trimmed = point;
	while (trimmed.size() > 1 && trimmed.back() == '/')
		trimmed.pop_back();
	size_t slash = trimmed.rfind('/');
	if (slash == std::string::npos)
		return trimmed;
	return trimmed.substr(slash + 1);
}

static bool
read_mounts(std::vector<Mount>* mounts, int* errorOut)
{
	FILE* file = fopen("/proc/self/mountinfo", "r");
	if (file == nullptr) {
		*errorOut = errno;
		return false;
	}
	char* line = nullptr;
	size_t cap = 0;
	while (getline(&line, &cap, file) != -1) {
		std::string text(line);
		size_t sep = text.find(" - ");
		if (sep == std::string::npos)
			continue;
		std::vector<std::string> left = split_fields(text.substr(0, sep));
		std::vector<std::string> right = split_fields(text.substr(sep + 3));
		if (left.size() < 6 || right.size() < 2)
			continue;
		Mount mount;
		mount.point = left[4];
		mount.options = left[5];
		if (sscanf(left[2].c_str(), "%u:%u", &mount.major, &mount.minor) != 2)
			continue;
		mount.fstype = right[0];
		mount.source = right[1];

		struct stat st;
		if (stat(mount.point.c_str(), &st) == 0) {
			mount.dev = st.st_dev;
			mount.root = st.st_ino;
		} else {
			mount.dev = makedev(mount.major, mount.minor);
			mount.root = 0;
		}
		mounts->push_back(mount);
	}
	free(line);
	fclose(file);
	return true;
}

static bool
removable(unsigned major, unsigned minor)
{
	char path[64];
	snprintf(path, sizeof(path), "/sys/dev/block/%u:%u/removable", major, minor);
	FILE* file = fopen(path, "r");
	if (file == nullptr)
		return false;
	int value = 0;
	int got = fscanf(file, "%d", &value);
	fclose(file);
	return got == 1 && value != 0;
}

static int
fill_info(const Mount& mount, struct fs_info* info)
{
	struct statvfs vfs;
	if (statvfs(mount.point.c_str(), &vfs) != 0)
		return -1;
	memset(info, 0, sizeof(*info));
	info->dev = mount.dev;
	info->root = mount.root;
	info->block_size = vfs.f_frsize != 0 ? static_cast<off_t>(vfs.f_frsize)
		: static_cast<off_t>(vfs.f_bsize);
	info->io_size = static_cast<off_t>(vfs.f_bsize);
	info->total_blocks = static_cast<off_t>(vfs.f_blocks);
	info->free_blocks = static_cast<off_t>(vfs.f_bfree);
	info->total_nodes = static_cast<off_t>(vfs.f_files);
	info->free_nodes = static_cast<off_t>(vfs.f_ffree);
	uint32 flags = 0;
	if (has_token(mount.options, "ro"))
		flags |= B_FS_IS_READONLY;
	if (!is_nonpersistent(mount.fstype))
		flags |= B_FS_IS_PERSISTENT;
	if (has_user_xattr(mount.fstype))
		flags |= B_FS_HAS_ATTR;
	if (supports_node_monitor(mount.fstype))
		flags |= B_FS_SUPPORTS_NODE_MONITORING;
	if (removable(mount.major, mount.minor))
		flags |= B_FS_IS_REMOVABLE;
	// B_FS_HAS_QUERY stays off. Queries are B_UNSUPPORTED until FS-007.
	info->flags = flags;
	copy_field(info->device_name, B_DEV_NAME_LENGTH, mount.source);
	copy_field(info->volume_name, B_FILE_NAME_LENGTH, volume_name(mount.point));
	copy_field(info->fsh_name, B_OS_NAME_LENGTH, mount.fstype);
	return 0;
}

}  // namespace fs
}  // namespace renku

extern "C" dev_t
dev_for_path(const char* path)
{
	if (path == nullptr) {
		errno = EINVAL;
		return static_cast<dev_t>(-1);
	}
	struct stat st;
	if (stat(path, &st) != 0)
		return static_cast<dev_t>(-1);
	return st.st_dev;
}

extern "C" dev_t
next_dev(int32* cookie)
{
	if (cookie == nullptr || *cookie < 0) {
		errno = EINVAL;
		return static_cast<dev_t>(-1);
	}
	std::lock_guard<std::mutex> guard(renku::fs::gMountLock);
	std::vector<renku::fs::Mount> mounts;
	int error = 0;
	if (!renku::fs::read_mounts(&mounts, &error)) {
		errno = error;
		return static_cast<dev_t>(-1);
	}
	std::vector<dev_t> unique;
	for (const renku::fs::Mount& mount : mounts) {
		if (std::find(unique.begin(), unique.end(), mount.dev) == unique.end())
			unique.push_back(mount.dev);
	}
	if (static_cast<size_t>(*cookie) >= unique.size()) {
		errno = EINVAL;
		return static_cast<dev_t>(-1);
	}
	dev_t device = unique[static_cast<size_t>(*cookie)];
	*cookie += 1;
	return device;
}

extern "C" int
fs_stat_dev(dev_t device, struct fs_info* info)
{
	if (info == nullptr) {
		errno = EINVAL;
		return -1;
	}
	std::lock_guard<std::mutex> guard(renku::fs::gMountLock);
	std::vector<renku::fs::Mount> mounts;
	int error = 0;
	if (!renku::fs::read_mounts(&mounts, &error)) {
		errno = error;
		return -1;
	}
	for (const renku::fs::Mount& mount : mounts) {
		if (mount.dev == device)
			return renku::fs::fill_info(mount, info);
	}
	errno = ENOENT;
	return -1;
}

extern "C" status_t
_kern_write_fs_info(dev_t /*device*/, const struct fs_info* /*info*/, int /*mask*/)
{
	// Linux has no generic volume rename. FS_WRITE_FSINFO_NAME cannot be honored.
	return B_NOT_SUPPORTED;
}
