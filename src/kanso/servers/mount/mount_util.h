// Block-device scan and mount-server settings. No mount, no unmount.
// Mounted state stays in libkanso's mountinfo list. This file does not
// grow a disk-device roster.
#ifndef KANSO_MOUNT_UTIL_H
#define KANSO_MOUNT_UTIL_H

#include <Message.h>

#include <cstdint>
#include <string>
#include <vector>

struct MountSettings {
	bool autoMountAll = true;
	bool autoMountAllBfs = false;
	bool suspended = false;
	bool initialMountAll = false;
	bool initialMountAllBfs = false;
	bool initialMountRestore = true;
	bool ejectWhenUnmounting = true;
	// UUID when blkid has one, otherwise the /dev path.
	std::vector<std::string> mounted;
};

struct BlockPart {
	std::string name;
	std::string devPath;
	std::string label;
	std::string fsType;
	std::string uuid;
	int64_t sizeBytes = 0;
	bool readOnly = false;
	bool removable = false;
	bool optical = false;
	bool partition = false;
};

MountSettings DefaultMountSettings();

// BFS flags cannot select a filesystem here. The copy the settings panel
// sees has those flags clear, and a BFS-only choice becomes "do nothing".
MountSettings EffectiveSettings(const MountSettings& in);

// replaceMounted is true for the settings file and false for a panel
// message, which does not carry the mounted list.
void UpdateSettings(MountSettings* settings, const BMessage& message,
	bool replaceMounted);
void WriteSettings(const MountSettings& settings, BMessage* message);
bool LoadSettings(const std::string& path, MountSettings* settings);
bool SaveSettings(const std::string& path, const MountSettings& settings);

bool WantHotplug(const MountSettings& settings, bool safeMode);
bool WantInitialAll(const MountSettings& settings, bool safeMode);
bool WantInitialRestore(const MountSettings& settings, bool safeMode);

// Directory names, not "." or "..". Uses getdents64 so Kanso's dirent.h,
// which is on the kit include path, cannot move d_name.
std::vector<std::string> ListDir(const std::string& path);

// sysClassBlock is a /sys/class/block tree (real or a test fixture).
// Parent disks that have partitions are omitted. loop, ram, dm-, zram,
// nbd and fd are omitted. The device node is /dev/<name>.
std::vector<BlockPart> ReadBlockSysfs(const std::string& sysClassBlock);

// libblkid on a file or a device node. Does not mount it.
bool ProbeFilesystem(const std::string& path, std::string* type,
	std::string* label, std::string* uuid);

// procFilesystems is the text of /proc/filesystems. nodev types and
// swap, LUKS and RAID members are rejected.
bool FilesystemAllowed(const std::string& type, const std::string& procFilesystems);

bool SwapListed(const std::string& devPath, const std::string& procSwaps);

// Already-mounted, the boot device, swap, and a type the kernel did not
// list are not mounted. readOnly is still eligible; the caller mounts it ro.
bool ShouldMount(const BlockPart& part, const std::string& procFilesystems,
	const std::string& procSwaps, const std::string& bootDevice, bool mounted);

struct Uevent {
	std::string action;
	std::string subsystem;
	std::string devname;
	std::string devtype;
};

// buf is a NETLINK_KOBJECT_UEVENT payload: "action@path" then NUL-separated
// KEY=VALUE fields. Returns false when DEVNAME is missing.
bool ParseUevent(const char* buf, size_t length, Uevent* out);

// /media/<label>, or /media/<dev> when the label is empty. A name already
// in `taken` gets a -dev suffix, then -2, -3, ...
std::string MountPointFor(const std::string& label, const std::string& devName,
	const std::vector<std::string>& taken);

#endif
