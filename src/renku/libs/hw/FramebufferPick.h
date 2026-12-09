#pragma once

#include <cstddef>

namespace renku {

// One fbdev node under a sysfs graphics class directory.
// path is /dev/fbN. name is the sysfs "name" file, without the newline.
struct FramebufferChoice {
	char path[64];
	char name[64];
	int index;
	int score;
};

// Early consoles (simpledrm, simple-framebuffer, EFI VGA, VESA VGA) score
// 10. An empty name scores 40. Any other name, including bochs and amdgpu
// fbdev emulation, scores 100. Higher wins. Equal scores keep the lowest
// fb index.
int FramebufferScore(const char* name);

// Read sysfsDir (RENKU_FB_SYSFS or /sys/class/graphics). Returns 0 and
// fills out, or -ENOENT when the directory has no fbN node, or -errno.
int PickFramebuffer(const char* sysfsDir, FramebufferChoice* out);

// Switch only when a next node was found, its path or name differs, and
// either it scores higher or the current node is gone. Equal scores do
// not flap. The same /dev/fbN reused with a new name (simpledrm handed
// the index to amdgpu) does switch.
bool FramebufferShouldSwitch(const char* currentPath, const char* currentName,
	int currentScore, const FramebufferChoice* next, bool currentNodeExists);

}
