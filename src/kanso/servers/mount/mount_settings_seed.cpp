// Host helper. Writes a settings file whose boot mode is "all disks"
// so a guest test can mount the extra disk. Not installed, and it does
// not change the server's own defaults.
#include "mount_util.h"

#include <cstdio>

int
main(int argc, char** argv)
{
	if (argc != 2) {
		fprintf(stderr, "usage: mount_settings_seed PATH\n");
		return 2;
	}
	MountSettings settings = DefaultMountSettings();
	settings.autoMountAll = true;
	settings.suspended = false;
	settings.initialMountAll = true;
	settings.initialMountRestore = false;
	settings.ejectWhenUnmounting = true;
	if (!SaveSettings(argv[1], settings)) {
		fprintf(stderr, "mount_settings_seed: could not write %s\n", argv[1]);
		return 1;
	}
	return 0;
}
