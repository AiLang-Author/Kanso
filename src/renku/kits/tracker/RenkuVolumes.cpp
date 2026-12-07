#include "RenkuVolumes.h"

#include <string.h>


namespace {

bool
IsUnder(const char* path, const char* root)
{
	size_t length = strlen(root);
	if (strncmp(path, root, length) != 0)
		return false;
	return path[length] == '\0' || path[length] == '/';
}


bool
IsPseudoType(const char* fsType)
{
	static const char* kTypes[] = {
		"proc", "sysfs", "devtmpfs", "devpts", "cgroup", "cgroup2",
		"pstore", "bpf", "tracefs", "debugfs", "securityfs", "configfs",
		"fusectl", "mqueue", "hugetlbfs", "ramfs", "autofs", "binfmt_misc",
		"efivarfs", "nsfs", "rpc_pipefs", "nfsd", "selinuxfs", "tmpfs",
		NULL
	};
	for (const char** type = kTypes; *type != NULL; ++type) {
		if (strcmp(fsType, *type) == 0)
			return true;
	}
	return false;
}

} // namespace


bool
RenkuVolumeVisibleOnDesktop(const char* fsType, const char* mountPoint)
{
	if (fsType == NULL || fsType[0] == '\0')
		return false;
	if (mountPoint == NULL || mountPoint[0] == '\0')
		return false;
	if (IsUnder(mountPoint, "/proc") || IsUnder(mountPoint, "/sys")
		|| IsUnder(mountPoint, "/dev") || IsUnder(mountPoint, "/run")) {
		return false;
	}
	if (IsPseudoType(fsType))
		return false;
	return true;
}
