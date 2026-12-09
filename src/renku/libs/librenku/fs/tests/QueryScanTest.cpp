#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif

#include "fs/path_cache.h"
#include "fs/query_scan.h"

#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/syscall.h>

#include <chrono>
#include <string>
#include <vector>

#include <TypeConstants.h>
#include <dirent.h>
#include <fs_attr.h>
#include <syscalls.h>

#include <gtest/gtest.h>

namespace {

class MAIL_Query : public ::testing::Test {
protected:
	void SetUp() override
	{
		char tmpl[] = "/tmp/renku-query-XXXXXX";
		ASSERT_NE(mkdtemp(tmpl), nullptr);
		root_ = tmpl;
		renku::fs::set_query_scan_root(root_.c_str());
		struct stat st;
		ASSERT_EQ(stat(root_.c_str(), &st), 0);
		device_ = st.st_dev;
	}

	void TearDown() override
	{
		renku::fs::set_query_scan_root(nullptr);
		if (!root_.empty())
			rm_tree(root_);
	}

	static void rm_tree(const std::string& path)
	{
		int fd = open(path.c_str(), O_RDONLY | O_DIRECTORY | O_CLOEXEC);
		if (fd < 0) {
			unlink(path.c_str());
			return;
		}
		char buf[8192];
		for (;;) {
			long n = syscall(SYS_getdents64, fd, buf, sizeof(buf));
			if (n <= 0)
				break;
			long off = 0;
			while (off < n) {
				uint16_t reclen = 0;
				memcpy(&reclen, buf + off + 16, sizeof(reclen));
				if (reclen < 19)
					break;
				const char* name = buf + off + 19;
				off += reclen;
				if (strcmp(name, ".") == 0 || strcmp(name, "..") == 0)
					continue;
				std::string child = path + "/" + name;
				struct stat st;
				if (lstat(child.c_str(), &st) == 0 && S_ISDIR(st.st_mode))
					rm_tree(child);
				else
					unlink(child.c_str());
			}
		}
		close(fd);
		rmdir(path.c_str());
	}

	void write_file(const std::string& path)
	{
		int fd = _kern_open(AT_FDCWD, path.c_str(), O_RDWR | O_CREAT | O_TRUNC, 0644);
		ASSERT_GT(fd, 0);
		ASSERT_EQ(_kern_close(fd), B_OK);
	}

	void write_string(const std::string& path, const char* attr, const char* value)
	{
		int fd = _kern_open(AT_FDCWD, path.c_str(), O_RDWR, 0);
		ASSERT_GT(fd, 0);
		ASSERT_EQ(fs_write_attr(fd, attr, B_STRING_TYPE, 0, value, strlen(value)),
			static_cast<ssize_t>(strlen(value)));
		ASSERT_EQ(_kern_close(fd), B_OK);
	}

	void write_int(const std::string& path, const char* attr, int32_t value)
	{
		int fd = _kern_open(AT_FDCWD, path.c_str(), O_RDWR, 0);
		ASSERT_GT(fd, 0);
		ASSERT_EQ(fs_write_attr(fd, attr, B_INT32_TYPE, 0, &value, sizeof(value)),
			static_cast<ssize_t>(sizeof(value)));
		ASSERT_EQ(_kern_close(fd), B_OK);
	}

	std::vector<std::string> run_query(const std::string& predicate)
	{
		std::vector<std::string> names;
		int fd = _kern_open_query(device_, predicate.c_str(), predicate.size(),
			0, -1, 0);
		EXPECT_GT(fd, 0) << predicate;
		if (fd <= 0)
			return names;
		auto start = std::chrono::steady_clock::now();
		for (;;) {
			auto elapsed = std::chrono::steady_clock::now() - start;
			if (elapsed > std::chrono::seconds(15)) {
				ADD_FAILURE() << "query walked too long: " << predicate;
				break;
			}
			char storage[512];
			auto* entry = reinterpret_cast<struct dirent*>(storage);
			ssize_t n = _kern_read_dir(fd, entry, sizeof(storage), 1);
			if (n == 0)
				break;
			if (n < 0) {
				ADD_FAILURE() << "read_dir " << n;
				break;
			}
			names.emplace_back(entry->d_name);
			lastParentDev_ = entry->d_pdev;
			lastParentIno_ = entry->d_pino;
			lastName_ = entry->d_name;
		}
		EXPECT_EQ(_kern_close(fd), B_OK);
		lastMillis_ = std::chrono::duration_cast<std::chrono::milliseconds>(
			std::chrono::steady_clock::now() - start).count();
		return names;
	}

	std::string root_;
	dev_t device_ = 0;
	dev_t lastParentDev_ = 0;
	ino_t lastParentIno_ = 0;
	std::string lastName_;
	int64_t lastMillis_ = 0;
};

TEST_F(MAIL_Query, AttributesAndParents)
{
	std::string dir = root_ + "/box";
	ASSERT_EQ(mkdir(dir.c_str(), 0755), 0);
	write_file(dir + "/unread");
	write_file(dir + "/seen");
	write_file(dir + "/queued");
	write_string(dir + "/unread", "MAIL:status", "New");
	write_string(dir + "/unread", "META:email", "ada@example");
	write_string(dir + "/seen", "MAIL:status", "Read");
	write_int(dir + "/queued", "MAIL:flags", 1);
	write_string(dir + "/queued", "MAIL:status", "Pending");

	auto unread = run_query("MAIL:status==\"New\"");
	ASSERT_EQ(unread.size(), 1u);
	EXPECT_EQ(unread[0], "unread");

	struct stat st;
	ASSERT_EQ(stat(dir.c_str(), &st), 0);
	EXPECT_EQ(lastParentDev_, st.st_dev);
	EXPECT_EQ(lastParentIno_, st.st_ino);
	std::string parent;
	EXPECT_EQ(renku::fs::resolve_node(lastParentDev_, lastParentIno_, parent), B_OK);
	EXPECT_EQ(parent, dir);

	auto either = run_query("(MAIL:flags==1)||(MAIL:status==\"Read\")");
	ASSERT_EQ(either.size(), 2u);

	auto person = run_query("META:email=ada@*");
	ASSERT_EQ(person.size(), 1u);
	EXPECT_EQ(person[0], "unread");

	auto both = run_query("(MAIL:status==\"New\")&&(META:email==\"ada@*\")");
	ASSERT_EQ(both.size(), 1u);

	auto none = run_query("MAIL:status==\"Missing\"");
	EXPECT_TRUE(none.empty());

	EXPECT_LT(_kern_open_query(device_, "???", 3, 0, -1, 0), 0);
}

TEST_F(MAIL_Query, ThousandMessages)
{
	std::string dir = root_ + "/bulk";
	ASSERT_EQ(mkdir(dir.c_str(), 0755), 0);
	for (int i = 0; i < 1000; i++) {
		char name[64];
		snprintf(name, sizeof(name), "%s/m%04d", dir.c_str(), i);
		write_file(name);
		write_string(name, "MAIL:status", "New");
		write_string(name, "MAIL:account", "bulk");
	}
	auto hits = run_query("MAIL:account==\"bulk\"");
	ASSERT_EQ(hits.size(), 1000u);
	printf("QUERY_1000_MS %lld\n", static_cast<long long>(lastMillis_));
	EXPECT_LT(lastMillis_, 10000);
}

}  // namespace
