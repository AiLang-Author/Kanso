// VFS attribute routing. A stub FileTreeAPI stands in for the AILang pool.
// Host files (vfs_file_id == 0) keep the xattr path.
#include "fs/descriptors.h"
#include "fs/filetree_api.h"
#include "fs/filetree_hook.h"

#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/xattr.h>

#include <algorithm>
#include <map>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

#include <StorageDefs.h>
#include <fs_attr.h>
#include <syscalls.h>

#include <gtest/gtest.h>

namespace {

constexpr int64_t kArrayMagic = 7133856912LL;
constexpr int64_t kHashMagic = 8244561397LL;

struct AttrBytes {
	int64_t type = 0;
	std::vector<char> bytes;
};

struct ResultBlock {
	std::vector<void*> allocs;
};

std::mutex gMu;
std::map<int64_t, std::map<std::string, AttrBytes>> gFiles;
std::map<int64_t, ResultBlock*> gResults;

void*
grab(ResultBlock* block, size_t bytes)
{
	void* memory = calloc(1, bytes == 0 ? 1 : bytes);
	block->allocs.push_back(memory);
	return memory;
}

void
put64(void* base, size_t offset, int64_t value)
{
	memcpy(static_cast<char*>(base) + offset, &value, sizeof(value));
}

int64_t
make_row(ResultBlock* block, const char* name, const char* type, const char* size)
{
	void* header = grab(block, 72);
	void* entries = grab(block, 8 * 32);
	put64(header, 0, kHashMagic);
	put64(header, 8, 8);
	put64(header, 16, 3);
	put64(header, 24, reinterpret_cast<int64_t>(entries));
	const char* keys[] = {"name", "type_code", "vsize"};
	const char* vals[] = {name, type, size};
	for (int slot = 0; slot < 3; slot++) {
		size_t klen = strlen(keys[slot]) + 1;
		size_t vlen = strlen(vals[slot]) + 1;
		char* key = static_cast<char*>(grab(block, klen));
		char* value = static_cast<char*>(grab(block, vlen));
		memcpy(key, keys[slot], klen);
		memcpy(value, vals[slot], vlen);
		size_t off = static_cast<size_t>(slot) * 32;
		put64(entries, off, 1);
		put64(entries, off + 8, reinterpret_cast<int64_t>(key));
		put64(entries, off + 16, reinterpret_cast<int64_t>(value));
	}
	return reinterpret_cast<int64_t>(header);
}

int64_t
stub_connect(const char*, int64_t, const char*, const char*, const char*)
{
	return 0;
}

int64_t
stub_disconnect(int64_t)
{
	return 0;
}

int64_t
stub_resolve(int64_t, const char* path)
{
	if (path != nullptr && strcmp(path, "/shared/docs") == 0)
		return 99;
	return 0;
}

int64_t
stub_set(int64_t, int64_t fileId, const char* name, int64_t type,
	const void* value, int64_t valueLen)
{
	if (name == nullptr || valueLen < 0 || (valueLen > 0 && value == nullptr))
		return -1;
	AttrBytes attr;
	attr.type = type;
	if (valueLen > 0) {
		const char* bytes = static_cast<const char*>(value);
		attr.bytes.assign(bytes, bytes + valueLen);
	}
	std::lock_guard<std::mutex> guard(gMu);
	gFiles[fileId][name] = std::move(attr);
	return 0;
}

int64_t
stub_get(int64_t, int64_t fileId, const char* name, void* buf, int64_t max,
	int64_t* typeOut)
{
	std::lock_guard<std::mutex> guard(gMu);
	auto file = gFiles.find(fileId);
	if (file == gFiles.end() || name == nullptr)
		return -1;
	auto attr = file->second.find(name);
	if (attr == file->second.end())
		return -1;
	if (static_cast<int64_t>(attr->second.bytes.size()) > max)
		return -1;
	if (!attr->second.bytes.empty() && buf != nullptr)
		memcpy(buf, attr->second.bytes.data(), attr->second.bytes.size());
	if (typeOut != nullptr)
		*typeOut = attr->second.type;
	return static_cast<int64_t>(attr->second.bytes.size());
}

int64_t
stub_stat(int64_t, int64_t fileId, const char* name, int64_t* typeOut,
	int64_t* sizeOut)
{
	std::lock_guard<std::mutex> guard(gMu);
	auto file = gFiles.find(fileId);
	if (file == gFiles.end() || name == nullptr)
		return -1;
	auto attr = file->second.find(name);
	if (attr == file->second.end())
		return -1;
	if (typeOut != nullptr)
		*typeOut = attr->second.type;
	if (sizeOut != nullptr)
		*sizeOut = static_cast<int64_t>(attr->second.bytes.size());
	return 0;
}

int64_t
stub_remove(int64_t, int64_t fileId, const char* name)
{
	std::lock_guard<std::mutex> guard(gMu);
	auto file = gFiles.find(fileId);
	if (file != gFiles.end() && name != nullptr)
		file->second.erase(name);
	return 0;
}

int64_t
stub_list(int64_t, int64_t fileId)
{
	std::vector<std::pair<std::string, AttrBytes>> rows;
	{
		std::lock_guard<std::mutex> guard(gMu);
		auto file = gFiles.find(fileId);
		if (file != gFiles.end()) {
			for (const auto& item : file->second)
				rows.push_back(item);
		}
	}
	ResultBlock* block = new ResultBlock;
	void* header = grab(block, 32);
	void* data = grab(block, rows.empty() ? 8 : rows.size() * 8);
	put64(header, 0, kArrayMagic);
	put64(header, 8, static_cast<int64_t>(rows.size()));
	put64(header, 16, static_cast<int64_t>(rows.size()));
	put64(header, 24, reinterpret_cast<int64_t>(data));
	for (size_t i = 0; i < rows.size(); i++) {
		std::string type = std::to_string(rows[i].second.type);
		std::string size = std::to_string(rows[i].second.bytes.size());
		int64_t row = make_row(block, rows[i].first.c_str(), type.c_str(),
			size.c_str());
		put64(data, i * 8, row);
	}
	int64_t result = reinterpret_cast<int64_t>(header);
	std::lock_guard<std::mutex> guard(gMu);
	gResults[result] = block;
	return result;
}

int64_t
stub_copy(int64_t, int64_t src, int64_t dst)
{
	std::lock_guard<std::mutex> guard(gMu);
	gFiles[dst] = gFiles[src];
	return 0;
}

int64_t
stub_destroy(int64_t result)
{
	ResultBlock* block = nullptr;
	{
		std::lock_guard<std::mutex> guard(gMu);
		auto it = gResults.find(result);
		if (it == gResults.end())
			return 0;
		block = it->second;
		gResults.erase(it);
	}
	for (void* memory : block->allocs)
		free(memory);
	delete block;
	return 0;
}

FileTreeAPI
make_api()
{
	FileTreeAPI api{};
	api.PG_Connect = stub_connect;
	api.PG_Disconnect = stub_disconnect;
	api.FileTree_Resolve = stub_resolve;
	api.FileTree_SetAttr = stub_set;
	api.FileTree_GetAttr = stub_get;
	api.FileTree_StatAttr = stub_stat;
	api.FileTree_ListAttrs = stub_list;
	api.FileTree_RemoveAttr = stub_remove;
	api.FileTree_CopyAttrs = stub_copy;
	api.PG_DestroyResult = stub_destroy;
	return api;
}

class VfsAttr : public ::testing::Test {
protected:
	void SetUp() override
	{
		umask_ = umask(0);
		char tmpl[] = "/tmp/kanso-vfs-attr-XXXXXX";
		char* made = mkdtemp(tmpl);
		ASSERT_NE(made, nullptr);
		root_ = made;
		path_ = root_ + "/host";
		fd_ = _kern_open(AT_FDCWD, path_.c_str(), O_RDWR | O_CREAT | O_TRUNC, 0644);
		ASSERT_GT(fd_, 0);
		api_ = make_api();
		kanso::fs::set_filetree_api(&api_, 1);
	}

	void TearDown() override
	{
		kanso::fs::set_filetree_api(nullptr, 0);
		kanso::fs::set_descriptor_vfs_file(fd_, 0);
		if (fd_ >= 0)
			_kern_close(fd_);
		if (!path_.empty())
			unlink(path_.c_str());
		if (!root_.empty())
			rmdir(root_.c_str());
		umask(umask_);
		std::lock_guard<std::mutex> guard(gMu);
		gFiles.clear();
	}

	mode_t umask_ = 0;
	std::string root_;
	std::string path_;
	int fd_ = -1;
	FileTreeAPI api_{};
};

}  // namespace

TEST_F(VfsAttr, HostXattrUnaffected)
{
	const char* mime = "text/plain";
	ASSERT_EQ(fs_write_attr(fd_, "BEOS:TYPE", 0x4d494d53, 0, mime, strlen(mime)),
		static_cast<ssize_t>(strlen(mime)));
	char buf[32] = {};
	ASSERT_EQ(fs_read_attr(fd_, "BEOS:TYPE", 0, 0, buf, sizeof(buf)),
		static_cast<ssize_t>(strlen(mime)));
	EXPECT_EQ(std::string(buf, strlen(mime)), mime);
	EXPECT_EQ(kanso::fs::descriptor_vfs_file(fd_), 0);

	char raw[64];
	ssize_t n = fgetxattr(fd_, "user.kanso.BEOS:TYPE", raw, sizeof(raw));
	ASSERT_GT(n, 4);
}

TEST_F(VfsAttr, RoutesThroughFileTree)
{
	const char* mime = "text/plain";
	ASSERT_EQ(fs_write_attr(fd_, "BEOS:TYPE", 0x4d494d53, 0, mime, strlen(mime)),
		static_cast<ssize_t>(strlen(mime)));

	kanso::fs::set_descriptor_vfs_file(fd_, 42);
	EXPECT_EQ(kanso::fs::descriptor_vfs_file(fd_), 42);

	char buf[32] = {};
	ASSERT_LT(fs_read_attr(fd_, "BEOS:TYPE", 0, 0, buf, sizeof(buf)), 0);
	EXPECT_EQ(errno, ENOENT);

	const uint32 type = 0x4d494d53;
	ASSERT_EQ(fs_write_attr(fd_, "BEOS:TYPE", type, 0, mime, strlen(mime)),
		static_cast<ssize_t>(strlen(mime)));
	ASSERT_EQ(fs_write_attr(fd_, "a/b%c", type, 0, "pq", 2), 2);
	ASSERT_EQ(fs_write_attr(fd_, "a/b%c", type, 2, "rs", 2), 2);

	char mangled[8] = {};
	ASSERT_EQ(fs_read_attr(fd_, "a/b%c", 0, 0, mangled, sizeof(mangled)), 4);
	EXPECT_EQ(std::string(mangled, 4), "pqrs");
	ASSERT_EQ(fs_read_attr(fd_, "a/b%c", 0, 2, mangled, 2), 2);
	EXPECT_EQ(std::string(mangled, 2), "rs");

	struct attr_info info;
	ASSERT_EQ(fs_stat_attr(fd_, "BEOS:TYPE", &info), 0);
	EXPECT_EQ(info.type, type);
	EXPECT_EQ(info.size, static_cast<off_t>(strlen(mime)));

	ASSERT_LT(fs_remove_attr(fd_, "missing"), 0);
	EXPECT_EQ(errno, ENOENT);

	int attrDir = _kern_open_attr_dir(fd_, nullptr, false);
	ASSERT_GT(attrDir, 0);
	std::vector<std::string> names;
	for (;;) {
		char storage[512];
		auto* entry = reinterpret_cast<struct dirent*>(storage);
		ssize_t count = _kern_read_dir(attrDir, entry, sizeof(storage), 1);
		ASSERT_GE(count, 0);
		if (count == 0)
			break;
		names.emplace_back(entry->d_name);
	}
	EXPECT_NE(std::find(names.begin(), names.end(), "BEOS:TYPE"), names.end());
	EXPECT_NE(std::find(names.begin(), names.end(), "a/b%c"), names.end());
	ASSERT_EQ(_kern_close(attrDir), B_OK);

	ASSERT_EQ(_kern_rename_attr(fd_, "a/b%c", fd_, "renamed"), B_OK);
	ASSERT_LT(fs_stat_attr(fd_, "a/b%c", &info), 0);
	ASSERT_EQ(fs_read_attr(fd_, "renamed", 0, 0, mangled, sizeof(mangled)), 4);

	int other = _kern_open(AT_FDCWD, (root_ + "/other").c_str(),
		O_RDWR | O_CREAT | O_TRUNC, 0644);
	ASSERT_GT(other, 0);
	kanso::fs::set_descriptor_vfs_file(other, 43);
	ASSERT_EQ(kanso::fs::copy_file_attributes(fd_, other), B_OK);
	ASSERT_EQ(fs_read_attr(other, "renamed", 0, 0, mangled, sizeof(mangled)), 4);
	ASSERT_EQ(fs_stat_attr(other, "BEOS:TYPE", &info), 0);

	int child = _kern_open_attr_dir(fd_, "/shared/docs", false);
	ASSERT_GT(child, 0);
	EXPECT_EQ(kanso::fs::descriptor_vfs_file(child), 99);
	ASSERT_EQ(_kern_close(child), B_OK);

	ASSERT_EQ(kanso::fs::copy_file_attributes(fd_, fd_), B_OK);
	kanso::fs::set_descriptor_vfs_file(other, 0);
	EXPECT_EQ(kanso::fs::copy_file_attributes(fd_, other), B_UNSUPPORTED);

	// The earlier host xattr is still on the inode. Clearing the VFS id
	// reads that, not the stub payload.
	kanso::fs::set_descriptor_vfs_file(fd_, 0);
	char host[32] = {};
	ASSERT_EQ(fs_read_attr(fd_, "BEOS:TYPE", 0, 0, host, sizeof(host)),
		static_cast<ssize_t>(strlen(mime)));
	EXPECT_EQ(std::string(host, strlen(mime)), mime);

	ASSERT_EQ(_kern_close(other), B_OK);
	unlink((root_ + "/other").c_str());
}
