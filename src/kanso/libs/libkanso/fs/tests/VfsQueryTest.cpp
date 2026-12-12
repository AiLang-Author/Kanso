// VFS query routing. A stub FileTreeAPI stands in for the AILang pool.
// TearDown restores the directory-walk backend so later tests still scan.
#include "fs/filetree_api.h"
#include "fs/filetree_hook.h"
#include "fs/query_scan.h"
#include "fs/vfs_query_backend.h"

#include <errno.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <map>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

#include <fs_index.h>
#include <syscalls.h>

#include <gtest/gtest.h>

namespace {

constexpr int64_t kArrayMagic = 7133856912LL;
constexpr int64_t kHashMagic = 8244561397LL;

struct ResultBlock {
	std::vector<void*> allocs;
};

struct QueryCall {
	std::string attr;
	std::string op;
	std::string value;
	int64_t parent = 0;
	bool predicate = false;
};

std::mutex gMu;
std::map<std::string, int64_t> gIndexes;
std::map<int64_t, ResultBlock*> gResults;
std::vector<QueryCall> gCalls;
int gCreateFail = 0;
int gQueryFail = 0;
int gDestroyCount = 0;
std::vector<std::pair<std::string, std::string>> gRows;
int64_t gBadMagic = 0;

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
make_row(ResultBlock* block, const char* id, const char* name, const char* parent)
{
	void* header = grab(block, 72);
	void* entries = grab(block, 8 * 32);
	put64(header, 0, kHashMagic);
	put64(header, 8, 8);
	put64(header, 16, 3);
	put64(header, 24, reinterpret_cast<int64_t>(entries));
	const char* keys[] = {"id", "name", "parent_id"};
	const char* vals[] = {id, name, parent};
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
make_result_locked()
{
	ResultBlock* block = new ResultBlock;
	void* header = grab(block, 32);
	void* data = grab(block, gRows.empty() ? 8 : gRows.size() * 8);
	put64(header, 0, gBadMagic != 0 ? gBadMagic : kArrayMagic);
	put64(header, 8, static_cast<int64_t>(gRows.size()));
	put64(header, 16, static_cast<int64_t>(gRows.size()));
	put64(header, 24, reinterpret_cast<int64_t>(data));
	for (size_t i = 0; i < gRows.size(); i++) {
		int64_t row = make_row(block, gRows[i].first.c_str(),
			gRows[i].second.c_str(), "4");
		put64(data, i * 8, row);
	}
	int64_t result = reinterpret_cast<int64_t>(header);
	gResults[result] = block;
	return result;
}

int64_t
stub_create(int64_t, const char* name, int64_t type)
{
	if (gCreateFail)
		return -1;
	if (name == nullptr)
		return -1;
	std::lock_guard<std::mutex> guard(gMu);
	gIndexes[name] = type;
	return 0;
}

int64_t
stub_stat(int64_t, const char* name)
{
	if (name == nullptr)
		return -1;
	std::lock_guard<std::mutex> guard(gMu);
	auto it = gIndexes.find(name);
	if (it == gIndexes.end())
		return -1;
	return it->second;
}

int64_t
stub_query(int64_t, const char* attr, const char* value, int64_t parent)
{
	QueryCall call;
	call.attr = attr != nullptr ? attr : "";
	call.op = "=";
	call.value = value != nullptr ? value : "";
	call.parent = parent;
	std::lock_guard<std::mutex> guard(gMu);
	gCalls.push_back(call);
	if (gQueryFail)
		return 0;
	return make_result_locked();
}

int64_t
stub_predicate(int64_t, const char* attr, const char* op, const char* value,
	int64_t valueLen, int64_t parent)
{
	QueryCall call;
	call.predicate = true;
	call.attr = attr != nullptr ? attr : "";
	call.op = op != nullptr ? op : "";
	if (value != nullptr && valueLen > 0)
		call.value.assign(value, static_cast<size_t>(valueLen));
	call.parent = parent;
	std::lock_guard<std::mutex> guard(gMu);
	gCalls.push_back(call);
	if (gQueryFail)
		return 0;
	return make_result_locked();
}

int64_t
stub_destroy(int64_t result)
{
	ResultBlock* block = nullptr;
	{
		std::lock_guard<std::mutex> guard(gMu);
		gDestroyCount++;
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

void
reset_stub()
{
	std::lock_guard<std::mutex> guard(gMu);
	for (auto& item : gResults) {
		for (void* memory : item.second->allocs)
			free(memory);
		delete item.second;
	}
	gResults.clear();
	gIndexes.clear();
	gCalls.clear();
	gRows.clear();
	gCreateFail = 0;
	gQueryFail = 0;
	gDestroyCount = 0;
	gBadMagic = 0;
}

class VfsQuery : public ::testing::Test {
protected:
	void SetUp() override
	{
		reset_stub();
		char tmpl[] = "/tmp/kanso-vfs-query-XXXXXX";
		char* dir = mkdtemp(tmpl);
		ASSERT_NE(dir, nullptr);
		root_ = dir;
		kanso::fs::set_query_scan_root(root_.c_str());
		memset(&api_, 0, sizeof(api_));
		api_.FileTree_CreateIndex = stub_create;
		api_.FileTree_StatIndex = stub_stat;
		api_.FileTree_Query = stub_query;
		api_.FileTree_QueryPredicate = stub_predicate;
		api_.PG_DestroyResult = stub_destroy;
		kanso::fs::init_vfs_query_backend(&api_, 1);
	}

	void TearDown() override
	{
		kanso::fs::init_vfs_query_backend(nullptr, 0);
		kanso::fs::set_filetree_api(nullptr, 0);
		kanso::fs::set_query_scan_root(nullptr);
		if (!root_.empty())
			rmdir(root_.c_str());
		reset_stub();
	}

	std::string root_;
	FileTreeAPI api_{};
};

}  // namespace

TEST_F(VfsQuery, CreateAndStatIndex)
{
	const dev_t device = 7;
	EXPECT_EQ(fs_create_index(device, nullptr, 42, 0), B_BAD_VALUE);
	EXPECT_EQ(fs_create_index(device, "BEOS:TYPE", 42, 0), B_OK);
	struct index_info info;
	memset(&info, 0x5a, sizeof(info));
	EXPECT_EQ(fs_stat_index(device, "BEOS:TYPE", &info), B_OK);
	EXPECT_EQ(info.type, static_cast<uint32>(42));
	EXPECT_EQ(info.size, 0);
	EXPECT_EQ(info.creation_time, 0);
	EXPECT_EQ(info.modification_time, 0);
	EXPECT_EQ(fs_stat_index(device, "missing", &info), B_ENTRY_NOT_FOUND);
	gCreateFail = 1;
	EXPECT_EQ(fs_create_index(device, "MAIL:status", 1, 0), B_ERROR);
	EXPECT_EQ(fs_open_index_dir(device), nullptr);
}

TEST_F(VfsQuery, EqualityReadsDirents)
{
	gRows.push_back({"10", "notes.txt"});
	gRows.push_back({"11", "letter.txt"});
	const char* query = "BEOS:TYPE == \"text/plain\"";
	const dev_t device = 42;
	int fd = _kern_open_query(device, query, strlen(query), 0, -1, 0);
	ASSERT_GT(fd, 0);
	ASSERT_EQ(gCalls.size(), 1u);
	EXPECT_EQ(gCalls[0].attr, "BEOS:TYPE");
	EXPECT_EQ(gCalls[0].value, "text/plain");
	EXPECT_EQ(gCalls[0].parent, 1);
	EXPECT_FALSE(gCalls[0].predicate);
	EXPECT_EQ(gDestroyCount, 0);

	char tiny[4];
	auto* small = reinterpret_cast<struct dirent*>(tiny);
	EXPECT_EQ(_kern_read_dir(fd, small, sizeof(tiny), 1), B_BUFFER_OVERFLOW);

	std::vector<std::string> names;
	std::vector<ino_t> ids;
	for (;;) {
		char storage[512];
		auto* entry = reinterpret_cast<struct dirent*>(storage);
		ssize_t n = _kern_read_dir(fd, entry, sizeof(storage), 1);
		ASSERT_GE(n, 0);
		if (n == 0)
			break;
		names.emplace_back(entry->d_name);
		ids.push_back(entry->d_ino);
		EXPECT_EQ(entry->d_dev, device);
		EXPECT_EQ(entry->d_pdev, device);
		EXPECT_EQ(entry->d_pino, static_cast<ino_t>(4));
	}
	ASSERT_EQ(names.size(), 2u);
	EXPECT_EQ(names[0], "notes.txt");
	EXPECT_EQ(names[1], "letter.txt");
	EXPECT_EQ(ids[0], static_cast<ino_t>(10));
	EXPECT_EQ(ids[1], static_cast<ino_t>(11));

	ASSERT_EQ(_kern_rewind_dir(fd), B_OK);
	char storage[512];
	auto* entry = reinterpret_cast<struct dirent*>(storage);
	ASSERT_GT(_kern_read_dir(fd, entry, sizeof(storage), 1), 0);
	EXPECT_STREQ(entry->d_name, "notes.txt");
	EXPECT_EQ(gCalls.size(), 1u);

	ASSERT_EQ(_kern_close(fd), B_OK);
	EXPECT_EQ(gDestroyCount, 1);
	EXPECT_TRUE(gResults.empty());
}

TEST_F(VfsQuery, PredicateParenthesesAndFallback)
{
	gRows.push_back({"3", "inbox"});
	const char* wrapped = "(MAIL:status != \"New\")";
	int fd = _kern_open_query(9, wrapped, strlen(wrapped), 0, -1, 0);
	ASSERT_GT(fd, 0);
	ASSERT_EQ(gCalls.size(), 1u);
	EXPECT_TRUE(gCalls[0].predicate);
	EXPECT_EQ(gCalls[0].attr, "MAIL:status");
	EXPECT_EQ(gCalls[0].op, "!=");
	EXPECT_EQ(gCalls[0].value, "New");
	EXPECT_EQ(gCalls[0].parent, 1);
	ASSERT_EQ(_kern_close(fd), B_OK);
	EXPECT_EQ(gDestroyCount, 1);

	const char* escaped = "MAIL:subject == \"a\\\"b\"";
	fd = _kern_open_query(9, escaped, strlen(escaped), 0, -1, 0);
	ASSERT_GT(fd, 0);
	ASSERT_EQ(gCalls.size(), 2u);
	EXPECT_EQ(gCalls[1].value, "a\"b");
	EXPECT_FALSE(gCalls[1].predicate);
	ASSERT_EQ(_kern_close(fd), B_OK);

	size_t before = gCalls.size();
	const char* compound =
		"(MAIL:status == \"New\") && (MAIL:from == \"*@example.com\")";
	fd = _kern_open_query(9, compound, strlen(compound), 0, -1, 0);
	ASSERT_GT(fd, 0);
	EXPECT_EQ(gCalls.size(), before);
	char storage[512];
	auto* entry = reinterpret_cast<struct dirent*>(storage);
	EXPECT_EQ(_kern_read_dir(fd, entry, sizeof(storage), 8), 0);
	ASSERT_EQ(_kern_close(fd), B_OK);

	before = gCalls.size();
	const char* glob = "BEOS:TYPE == \"text/*\"";
	fd = _kern_open_query(9, glob, strlen(glob), 0, -1, 0);
	ASSERT_GT(fd, 0);
	EXPECT_EQ(gCalls.size(), before);
	ASSERT_EQ(_kern_close(fd), B_OK);

	before = gCalls.size();
	EXPECT_LT(_kern_open_query(9, "???", 3, 0, -1, 0), 0);
	EXPECT_EQ(gCalls.size(), before);

	gQueryFail = 1;
	const char* plain = "BEOS:TYPE == \"text/plain\"";
	EXPECT_EQ(_kern_open_query(9, plain, strlen(plain), 0, -1, 0), B_ERROR);
	gQueryFail = 0;

	gBadMagic = 1;
	gRows.clear();
	gRows.push_back({"1", "bad"});
	EXPECT_LT(_kern_open_query(9, plain, strlen(plain), 0, -1, 0), 0);
	EXPECT_EQ(gDestroyCount, 3);
}

TEST_F(VfsQuery, RestoreLeavesScanBackend)
{
	kanso::fs::init_vfs_query_backend(nullptr, 0);
	const dev_t device = 7;
	EXPECT_EQ(fs_create_index(device, "BEOS:TYPE", 0, 0), B_UNSUPPORTED);
	EXPECT_EQ(fs_stat_index(device, "BEOS:TYPE", nullptr), B_UNSUPPORTED);
	const char* query = "name==\"zzz\"";
	int fd = _kern_open_query(device, query, strlen(query), 0, -1, 0);
	ASSERT_GT(fd, 0);
	char storage[512];
	auto* entry = reinterpret_cast<struct dirent*>(storage);
	EXPECT_EQ(_kern_read_dir(fd, entry, sizeof(storage), 4), 0);
	ASSERT_EQ(_kern_close(fd), B_OK);
	EXPECT_TRUE(gCalls.empty());
}
