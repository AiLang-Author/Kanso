#include "AudioWalk.h"

#include <gtest/gtest.h>

#include <cerrno>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <string>
#include <sys/stat.h>
#include <sys/xattr.h>
#include <unistd.h>


namespace {

bool
write_file(const std::string& path)
{
	std::ofstream out(path, std::ios::binary);
	out << "x";
	return out.good();
}

bool
set_attr(const std::string& path, const char* name, const char* value)
{
	char raw[128];
	uint32_t type = 0x4D494D53;
	std::memcpy(raw, &type, 4);
	size_t length = std::strlen(value);
	if (length + 5 > sizeof(raw))
		return false;
	std::memcpy(raw + 4, value, length + 1);
	return ::setxattr(path.c_str(), name, raw, 4 + length + 1, 0) == 0;
}

std::string
make_tree()
{
	char tmpl[] = "/tmp/apps2-audio-XXXXXX";
	char* dir = mkdtemp(tmpl);
	if (dir == nullptr)
		return std::string();
	std::string root(dir);
	if (!write_file(root + "/song.mp3"))
		return std::string();
	if (!set_attr(root + "/song.mp3", "user.kanso.BEOS:TYPE", "audio/mpeg")) {
		// /tmp may be a tmpfs without user xattrs. The work tree is ext4.
		std::string fallback = "apps2-audio-walk";
		::unlink((root + "/song.mp3").c_str());
		::rmdir(root.c_str());
		if (::mkdir(fallback.c_str(), 0755) != 0 && errno != EEXIST)
			return std::string();
		root = fallback;
		if (!write_file(root + "/song.mp3"))
			return std::string();
		if (!set_attr(root + "/song.mp3", "user.kanso.BEOS:TYPE", "audio/mpeg"))
			return std::string();
	}
	EXPECT_TRUE(write_file(root + "/notes.txt"));
	EXPECT_TRUE(set_attr(root + "/notes.txt", "user.kanso.BEOS:TYPE", "text/plain"));
	EXPECT_TRUE(write_file(root + "/bare.mp3"));
	EXPECT_TRUE(::mkdir((root + "/sub").c_str(), 0755) == 0 || errno == EEXIST);
	EXPECT_TRUE(write_file(root + "/sub/tune.wav"));
	EXPECT_TRUE(set_attr(root + "/sub/tune.wav", "user.kanso.BEOS:TYPE", "audio/x-wav"));
	EXPECT_TRUE(set_attr(root + "/sub/tune.wav", "user.kanso.Audio:Title", "Night Drive"));
	EXPECT_TRUE(::symlink("song.mp3", (root + "/linked.mp3").c_str()) == 0
		|| errno == EEXIST);
	return root;
}

const AudioFile*
find_name(const std::vector<AudioFile>& files, const char* name)
{
	for (const AudioFile& file : files) {
		if (file.name == name)
			return &file;
	}
	return nullptr;
}

}  // namespace


TEST(APPS2_MusicCollection, AudioTypeWalk)
{
	std::string root = make_tree();
	ASSERT_FALSE(root.empty()) << "could not store a user.kanso.BEOS:TYPE xattr";

	struct stat st;
	ASSERT_EQ(::stat(root.c_str(), &st), 0);

	std::vector<AudioFile> all = list_audio_files(root, st.st_dev, "");
	EXPECT_NE(find_name(all, "song.mp3"), nullptr);
	EXPECT_NE(find_name(all, "tune.wav"), nullptr);
	EXPECT_EQ(find_name(all, "notes.txt"), nullptr);
	EXPECT_EQ(find_name(all, "bare.mp3"), nullptr);
	EXPECT_EQ(find_name(all, "linked.mp3"), nullptr);

	std::vector<AudioFile> byName = list_audio_files(root, st.st_dev, "SONG");
	EXPECT_NE(find_name(byName, "song.mp3"), nullptr);
	EXPECT_EQ(find_name(byName, "tune.wav"), nullptr);

	std::vector<AudioFile> byTitle = list_audio_files(root, st.st_dev, "night");
	EXPECT_EQ(find_name(byTitle, "song.mp3"), nullptr);
	EXPECT_NE(find_name(byTitle, "tune.wav"), nullptr);

	std::vector<AudioFile> otherDev = list_audio_files(root, st.st_dev + 1, "");
	EXPECT_TRUE(otherDev.empty());
}
