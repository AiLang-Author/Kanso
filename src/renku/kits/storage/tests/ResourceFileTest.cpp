#include <File.h>
#include <ResourceFile.h>
#include <Resources.h>
#include <ResourcesContainer.h>
#include <TypeConstants.h>

#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>

#include <sys/wait.h>

#include <gtest/gtest.h>

namespace {

std::string
RunCapture(const std::string& command, int* statusOut)
{
	std::string wrapped = command + " 2>&1";
	FILE* pipe = popen(wrapped.c_str(), "r");
	if (pipe == nullptr) {
		if (statusOut != nullptr)
			*statusOut = -1;
		return "";
	}
	std::string output;
	char buffer[512];
	while (fgets(buffer, sizeof(buffer), pipe) != nullptr)
		output += buffer;
	int status = pclose(pipe);
	if (statusOut != nullptr) {
		if (WIFEXITED(status))
			*statusOut = WEXITSTATUS(status);
		else
			*statusOut = -1;
	}
	return output;
}

bool
CopyFile(const std::string& from, const std::string& to)
{
	std::error_code error;
	std::filesystem::copy_file(from, to,
		std::filesystem::copy_options::overwrite_existing, error);
	return !error;
}

std::string
TempPath(const char* name)
{
	return std::string("/tmp/") + name;
}

}  // namespace

TEST(ResourceFile, StrippedElfKeepsBothResources)
{
	const char* probe = RENKU_RSRC_PROBE;
	ASSERT_NE(probe, nullptr);
	if (!std::filesystem::exists(probe))
		GTEST_SKIP() << "probe was not built";

	const std::string stripped = TempPath("renku-rsrc-stripped");
	ASSERT_TRUE(CopyFile(probe, stripped));

	int status = -1;
	std::string output = RunCapture(
		std::string("strip --strip-unneeded ") + stripped, &status);
	ASSERT_EQ(0, status) << output;

	const std::string paths[2] = {probe, stripped};
	for (const std::string& path : paths) {
		BFile file(path.c_str(), B_READ_ONLY);
		ASSERT_EQ(B_OK, file.InitCheck()) << path;
		BResources resources;
		ASSERT_EQ(B_OK, resources.SetTo(&file, false)) << path;
		ASSERT_EQ(B_OK, resources.InitCheck()) << path;

		size_t alphaSize = 0;
		const void* alpha = resources.LoadResource(B_STRING_TYPE, 1, &alphaSize);
		ASSERT_NE(alpha, nullptr) << path;
		ASSERT_GE(alphaSize, 3u) << path;
		EXPECT_EQ(0, memcmp(alpha, "one", 3)) << path;

		size_t betaSize = 0;
		const void* beta = resources.LoadResource(B_STRING_TYPE, 2, &betaSize);
		ASSERT_NE(beta, nullptr) << path;
		ASSERT_GE(betaSize, 3u) << path;
		EXPECT_EQ(0, memcmp(beta, "two", 3)) << path;

		EXPECT_TRUE(resources.HasResource(B_STRING_TYPE, "alpha"));
		EXPECT_TRUE(resources.HasResource(B_STRING_TYPE, "beta"));
	}
	std::filesystem::remove(stripped);
}

TEST(ResourceFile, ElfWithoutSectionHasNoResources)
{
	const char* path = RENKU_EMPTY_ELF;
	ASSERT_TRUE(std::filesystem::exists(path));

	BFile file(path, B_READ_ONLY);
	ASSERT_EQ(B_OK, file.InitCheck());

	BPrivate::Storage::ResourceFile resourceFile;
	EXPECT_EQ(B_OK, resourceFile.SetTo(&file, false));
	EXPECT_EQ(B_OK, resourceFile.InitCheck());
	BPrivate::Storage::ResourcesContainer container;
	EXPECT_EQ(B_OK, resourceFile.InitContainer(container));
	EXPECT_EQ(0, container.CountResources());

	BResources resources;
	EXPECT_EQ(B_OK, resources.SetTo(&file, false));
	EXPECT_EQ(B_OK, resources.InitCheck());
	EXPECT_FALSE(resources.HasResource(B_STRING_TYPE, 1));
	size_t size = 99;
	EXPECT_EQ(nullptr, resources.LoadResource(B_STRING_TYPE, 1, &size));
}

TEST(ResourceFile, WritingAnElfIsNotSupported)
{
	const char* source = RENKU_EMPTY_ELF;
	const std::string copy = TempPath("renku-rsrc-write");
	ASSERT_TRUE(CopyFile(source, copy));

	BFile file(copy.c_str(), B_READ_WRITE);
	ASSERT_EQ(B_OK, file.InitCheck());

	BPrivate::Storage::ResourceFile resourceFile;
	EXPECT_EQ(B_NOT_SUPPORTED, resourceFile.SetTo(&file, true));

	BResources resources;
	EXPECT_EQ(B_OK, resources.SetTo(&file, false));
	EXPECT_EQ(B_NOT_SUPPORTED, resources.Sync());

	BResources clobber;
	EXPECT_EQ(B_NOT_SUPPORTED, clobber.SetTo(&file, true));

	std::filesystem::remove(copy);
}

TEST(ResourceFile, RcDecompileRoundTripsDeskbar)
{
	const char* rc = RENKU_RC;
	const char* rdef = RENKU_DESKBAR_RDEF;
	if (rc == nullptr || rc[0] == '\0' || !std::filesystem::exists(rc))
		GTEST_SKIP() << "renku-rc is not available";
	ASSERT_TRUE(std::filesystem::exists(rdef));

	const std::string first = TempPath("renku-deskbar-a.rsrc");
	const std::string decoded = TempPath("renku-deskbar-a.rdef");
	const std::string second = TempPath("renku-deskbar-b.rsrc");

	int status = -1;
	std::string output = RunCapture(
		std::string(rc) + " -o " + first + " " + rdef, &status);
	ASSERT_EQ(0, status) << output;

	output = RunCapture(
		std::string(rc) + " -d -o " + decoded + " " + first, &status);
	ASSERT_EQ(0, status) << output;

	output = RunCapture(
		std::string(rc) + " -o " + second + " " + decoded, &status);
	ASSERT_EQ(0, status) << output;

	BFile fileA(first.c_str(), B_READ_ONLY);
	BFile fileB(second.c_str(), B_READ_ONLY);
	ASSERT_EQ(B_OK, fileA.InitCheck());
	ASSERT_EQ(B_OK, fileB.InitCheck());
	BResources a;
	BResources b;
	ASSERT_EQ(B_OK, a.SetTo(&fileA, false));
	ASSERT_EQ(B_OK, b.SetTo(&fileB, false));

	int32 index = 0;
	for (;; index++) {
		type_code typeA = 0;
		type_code typeB = 0;
		int32 idA = 0;
		int32 idB = 0;
		const char* nameA = nullptr;
		const char* nameB = nullptr;
		size_t lengthA = 0;
		size_t lengthB = 0;
		bool hasA = a.GetResourceInfo(index, &typeA, &idA, &nameA, &lengthA);
		bool hasB = b.GetResourceInfo(index, &typeB, &idB, &nameB, &lengthB);
		ASSERT_EQ(hasA, hasB) << index;
		if (!hasA)
			break;
		EXPECT_EQ(typeA, typeB) << index;
		EXPECT_EQ(idA, idB) << index;
		EXPECT_EQ(lengthA, lengthB) << index;
		size_t loadedA = 0;
		size_t loadedB = 0;
		const void* dataA = a.LoadResource(typeA, idA, &loadedA);
		const void* dataB = b.LoadResource(typeB, idB, &loadedB);
		ASSERT_NE(dataA, nullptr) << index;
		ASSERT_NE(dataB, nullptr) << index;
		ASSERT_EQ(loadedA, loadedB) << index;
		EXPECT_EQ(0, memcmp(dataA, dataB, loadedA)) << index;
	}
	EXPECT_GT(index, 0);

	std::filesystem::remove(first);
	std::filesystem::remove(decoded);
	std::filesystem::remove(second);
}
