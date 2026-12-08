#include "AudioWalk.h"

#include <cctype>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <string>
#include <sys/stat.h>
#include <sys/xattr.h>

namespace fs = std::filesystem;

namespace {

constexpr uint32_t kMimeStringType = 0x4D494D53;
constexpr uint32_t kStringType = 0x43535452;
constexpr char kTypeAttr[] = "user.haiku.BEOS:TYPE";

std::string
lower_copy(std::string text)
{
	for (char& c : text)
		c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
	return text;
}

bool
contains_ci(const std::string& haystack, const std::string& needle)
{
	if (needle.empty())
		return true;
	return lower_copy(haystack).find(lower_copy(needle)) != std::string::npos;
}

std::string
attr_payload(const std::string& path, const char* name)
{
	char buf[512];
	ssize_t got = ::getxattr(path.c_str(), name, buf, sizeof(buf) - 1);
	if (got < 4)
		return std::string();
	uint32_t type = 0;
	std::memcpy(&type, buf, sizeof(type));
	if (type != kMimeStringType && type != kStringType)
		return std::string();
	size_t length = static_cast<size_t>(got) - 4;
	while (length > 0 && buf[4 + length - 1] == '\0')
		length--;
	return std::string(buf + 4, length);
}

bool
is_audio_type(const std::string& type)
{
	return type.compare(0, 6, "audio/") == 0;
}

}  // namespace

std::vector<AudioFile>
list_audio_files(const std::string& root, dev_t rootDev, const std::string& query)
{
	std::vector<AudioFile> hits;
	std::error_code ec;
	if (root.empty() || !fs::is_directory(root, ec))
		return hits;

	fs::recursive_directory_iterator it(root,
		fs::directory_options::skip_permission_denied, ec);
	fs::recursive_directory_iterator end;
	for (; !ec && it != end; it.increment(ec)) {
		const fs::directory_entry& entry = *it;
		std::error_code one;
		if (entry.is_symlink(one)) {
			it.disable_recursion_pending();
			continue;
		}
		struct stat st;
		if (::lstat(entry.path().c_str(), &st) != 0) {
			it.disable_recursion_pending();
			continue;
		}
		if (st.st_dev != rootDev) {
			it.disable_recursion_pending();
			continue;
		}
		if (S_ISDIR(st.st_mode))
			continue;
		if (!S_ISREG(st.st_mode))
			continue;

		std::string path = entry.path().string();
		std::string type = attr_payload(path, kTypeAttr);
		if (!is_audio_type(type))
			continue;
		std::string name = entry.path().filename().string();
		if (!query.empty()) {
			bool match = contains_ci(name, query);
			if (!match)
				match = contains_ci(attr_payload(path, "user.haiku.Audio:Title"), query);
			if (!match)
				match = contains_ci(attr_payload(path, "user.haiku.Audio:Album"), query);
			if (!match)
				match = contains_ci(attr_payload(path, "user.haiku.Audio:Artist"), query);
			if (!match)
				continue;
		}
		AudioFile file;
		file.path = path;
		file.name = name;
		hits.push_back(file);
	}
	return hits;
}
