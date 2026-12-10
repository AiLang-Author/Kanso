#include "FramebufferPick.h"

#include <cerrno>
#include <cstdio>
#include <cstring>

#include <dirent.h>
#include <stdlib.h>

namespace kanso {
namespace {

void CopyField(char* dst, size_t n, const char* src) {
	if (n == 0)
		return;
	if (src == nullptr)
		src = "";
	std::strncpy(dst, src, n - 1);
	dst[n - 1] = '\0';
}

bool NameHas(const char* name, const char* needle) {
	return name != nullptr && std::strstr(name, needle) != nullptr;
}

}  // namespace

int FramebufferScore(const char* name) {
	if (name == nullptr || name[0] == '\0')
		return 40;
	if (NameHas(name, "simpledrm") || NameHas(name, "simple-framebuffer")
		|| NameHas(name, "EFI VGA") || NameHas(name, "VESA VGA"))
		return 10;
	return 100;
}

int PickFramebuffer(const char* sysfsDir, FramebufferChoice* out) {
	if (sysfsDir == nullptr || sysfsDir[0] == '\0' || out == nullptr)
		return -EINVAL;

	DIR* dir = ::opendir(sysfsDir);
	if (dir == nullptr)
		return -errno;

	bool found = false;
	FramebufferChoice best;
	std::memset(&best, 0, sizeof(best));
	best.score = -1;
	best.index = 0;

	while (dirent* ent = ::readdir(dir)) {
		if (std::strncmp(ent->d_name, "fb", 2) != 0)
			continue;
		char* end = nullptr;
		long idx = ::strtol(ent->d_name + 2, &end, 10);
		if (end == ent->d_name + 2 || *end != '\0' || idx < 0 || idx > 31)
			continue;

		char namePath[512];
		int nw = std::snprintf(namePath, sizeof(namePath), "%s/%s/name",
			sysfsDir, ent->d_name);
		if (nw < 0 || static_cast<size_t>(nw) >= sizeof(namePath))
			continue;

		char name[64];
		name[0] = '\0';
		FILE* nf = std::fopen(namePath, "r");
		if (nf != nullptr) {
			if (std::fgets(name, sizeof(name), nf) == nullptr)
				name[0] = '\0';
			std::fclose(nf);
			size_t len = std::strlen(name);
			if (len > 0 && name[len - 1] == '\n')
				name[len - 1] = '\0';
		}

		int score = FramebufferScore(name);
		if (!found || score > best.score || (score == best.score && idx < best.index)) {
			found = true;
			std::memset(&best, 0, sizeof(best));
			std::snprintf(best.path, sizeof(best.path), "/dev/fb%ld", idx);
			CopyField(best.name, sizeof(best.name), name);
			best.index = static_cast<int>(idx);
			best.score = score;
		}
	}
	::closedir(dir);
	if (!found)
		return -ENOENT;
	*out = best;
	return 0;
}

bool FramebufferShouldSwitch(const char* currentPath, const char* currentName,
	int currentScore, const FramebufferChoice* next, bool currentNodeExists) {
	if (next == nullptr || next->path[0] == '\0')
		return false;
	if (currentPath == nullptr)
		currentPath = "";
	if (currentName == nullptr)
		currentName = "";
	bool pathChanged = std::strcmp(currentPath, next->path) != 0;
	bool nameChanged = std::strcmp(currentName, next->name) != 0;
	if (!pathChanged && !nameChanged)
		return false;
	if (!currentNodeExists)
		return true;
	return next->score > currentScore;
}

bool FramebufferModeIsFallback(int width, int height) {
	return width > 0 && height > 0 && width <= 640 && height <= 480;
}

void FramebufferPreferredMode(const unsigned char* edid, size_t length,
	FramebufferMode* out) {
	static const unsigned char kHeader[8] = {
		0x00, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x00
	};
	out->width = 1024;
	out->height = 768;
	if (edid == nullptr || length < 128)
		return;
	if (std::memcmp(edid, kHeader, sizeof(kHeader)) != 0)
		return;
	const unsigned char* d = edid + 54;
	unsigned clock = (unsigned)d[0] | ((unsigned)d[1] << 8);
	if (clock == 0)
		return;
	int ha = (int)d[2] | ((int)(d[4] & 0xf0) << 4);
	int va = (int)d[5] | ((int)(d[7] & 0xf0) << 4);
	if (ha < 640 || va < 480 || ha > 7680 || va > 4320)
		return;
	out->width = ha;
	out->height = va;
}

}  // namespace kanso
