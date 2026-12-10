// A flattened entry_ref carries its directory path, so a process that never
// opened that directory can still resolve it (fs/compat_types.h).
//
// Each case forks before the parent makes the directory. The child's path
// cache therefore has never seen it, the same as an app receiving
// B_REFS_RECEIVED from Tracker.

#include <gtest/gtest.h>

#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#include <string>
#include <vector>

#include <Entry.h>
#include <Message.h>
#include <Path.h>

namespace {

enum ChildResult {
	kResolved = 0,
	kNotResolved = 1,
	kWrongPath = 2,
	kIoError = 3,
};

bool
read_all(int fd, std::vector<char>& out)
{
	char buffer[4096];
	ssize_t got;
	while ((got = read(fd, buffer, sizeof(buffer))) > 0)
		out.insert(out.end(), buffer, buffer + got);
	return got == 0;
}

// Child: read "expected path\0" then the payload, decode it as a BMessage
// (asMessage) or a flattened BPath, and report whether the ref resolves.
int
child_main(int fd, bool asMessage)
{
	std::vector<char> data;
	if (!read_all(fd, data))
		return kIoError;
	const char* expected = data.data();
	size_t headLength = strnlen(expected, data.size());
	if (headLength == data.size())
		return kIoError;
	const char* payload = expected + headLength + 1;
	ssize_t payloadSize = data.size() - headLength - 1;

	BPath path;
	if (asMessage) {
		BMessage message;
		if (message.Unflatten(payload) != B_OK)
			return kIoError;
		entry_ref ref;
		if (message.FindRef("refs", &ref) != B_OK)
			return kIoError;
		if (path.SetTo(&ref) != B_OK)
			return kNotResolved;
	} else {
		if (path.Unflatten(B_REF_TYPE, payload, payloadSize) != B_OK)
			return kNotResolved;
	}
	return strcmp(path.Path(), expected) == 0 ? kResolved : kWrongPath;
}

class RefWire : public ::testing::Test {
protected:
	void SetUp() override
	{
		char base[] = "/tmp/kanso-refwire-XXXXXX";
		ASSERT_NE(mkdtemp(base), nullptr);
		fBase = base;
	}

	void TearDown() override
	{
		std::string command = "rm -rf '" + fBase + "'";
		system(command.c_str());
	}

	// Fork, then let make() build the payload in the parent only.
	template<typename Make>
	int RunChild(bool asMessage, Make make)
	{
		int fds[2];
		EXPECT_EQ(pipe(fds), 0);
		pid_t pid = fork();
		if (pid == 0) {
			close(fds[1]);
			_exit(child_main(fds[0], asMessage));
		}
		close(fds[0]);
		std::string expected;
		std::vector<char> payload;
		make(expected, payload);
		std::vector<char> all(expected.begin(), expected.end());
		all.push_back('\0');
		all.insert(all.end(), payload.begin(), payload.end());
		EXPECT_EQ(write(fds[1], all.data(), all.size()), (ssize_t)all.size());
		close(fds[1]);
		int status = 0;
		EXPECT_EQ(waitpid(pid, &status, 0), pid);
		return WIFEXITED(status) ? WEXITSTATUS(status) : -1;
	}

	// The directory and file are created after the fork.
	std::string MakeFile()
	{
		std::string dir = fBase + "/unseen";
		EXPECT_EQ(mkdir(dir.c_str(), 0700), 0);
		std::string file = dir + "/document.txt";
		FILE* f = fopen(file.c_str(), "w");
		EXPECT_NE(f, nullptr);
		if (f != nullptr)
			fclose(f);
		return file;
	}

	static void Flatten(const BMessage& message, std::vector<char>& out)
	{
		out.resize(message.FlattenedSize());
		EXPECT_EQ(message.Flatten(out.data(), out.size()), B_OK);
	}

	std::string fBase;
};

}  // namespace

TEST_F(RefWire, MessageRefResolvesInOtherProcess)
{
	int result = RunChild(true, [&](std::string& expected,
			std::vector<char>& payload) {
		expected = MakeFile();
		entry_ref ref;
		ASSERT_EQ(BEntry(expected.c_str()).GetRef(&ref), B_OK);
		BMessage message(B_REFS_RECEIVED);
		ASSERT_EQ(message.AddRef("refs", &ref), B_OK);
		Flatten(message, payload);
	});
	EXPECT_EQ(result, kResolved);
}

TEST_F(RefWire, FlattenedPathResolvesInOtherProcess)
{
	int result = RunChild(false, [&](std::string& expected,
			std::vector<char>& payload) {
		expected = MakeFile();
		BPath path(expected.c_str());
		ASSERT_EQ(path.InitCheck(), B_OK);
		payload.resize(path.FlattenedSize());
		ASSERT_EQ(path.Flatten(payload.data(), payload.size()), B_OK);
	});
	EXPECT_EQ(result, kResolved);
}

// Without the path tail the receiver can't resolve the ref. This is the
// bug the tail fixes, and it shows the fork really hides the directory.
TEST_F(RefWire, RefWithoutPathDoesNotResolve)
{
	int result = RunChild(false, [&](std::string& expected,
			std::vector<char>& payload) {
		expected = MakeFile();
		BPath path(expected.c_str());
		payload.resize(path.FlattenedSize());
		ASSERT_EQ(path.Flatten(payload.data(), payload.size()), B_OK);
		// Keep header + "document.txt\0", drop the directory path.
		size_t nameEnd = 12 + strlen("document.txt") + 1;
		ASSERT_GT(payload.size(), nameEnd);
		payload.resize(nameEnd);
	});
	EXPECT_EQ(result, kNotResolved);
}

// A path that is not the ref's directory (another inode) is ignored.
TEST_F(RefWire, WrongDirectoryPathIsIgnored)
{
	int result = RunChild(false, [&](std::string& expected,
			std::vector<char>& payload) {
		expected = MakeFile();
		BPath path(expected.c_str());
		payload.resize(path.FlattenedSize());
		ASSERT_EQ(path.Flatten(payload.data(), payload.size()), B_OK);
		size_t nameEnd = 12 + strlen("document.txt") + 1;
		payload.resize(nameEnd);
		std::string wrong = fBase;  // exists, but a different inode
		payload.insert(payload.end(), wrong.begin(), wrong.end());
		payload.push_back('\0');
	});
	EXPECT_EQ(result, kNotResolved);
}
