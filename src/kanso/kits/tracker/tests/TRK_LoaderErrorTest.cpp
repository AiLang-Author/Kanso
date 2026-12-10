#include "KansoLoaderError.h"

#include <cstdlib>
#include <fstream>
#include <string>

#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

#include <gtest/gtest.h>

namespace {

class TempDir {
public:
	TempDir()
	{
		char tmpl[] = "/tmp/trk-loader-XXXXXX";
		char* made = ::mkdtemp(tmpl);
		if (made != nullptr)
			fPath = made;
	}

	~TempDir()
	{
		if (fPath.empty())
			return;
		const std::string command = "rm -rf -- " + fPath;
		std::system(command.c_str());
	}

	const std::string& Path() const { return fPath; }

private:
	std::string fPath;
};

bool
WriteFile(const std::string& path, const std::string& body)
{
	std::ofstream out(path);
	if (!out)
		return false;
	out << body;
	return static_cast<bool>(out);
}

int
Shell(const std::string& command)
{
	const int rc = std::system(command.c_str());
	if (rc < 0 || !WIFEXITED(rc))
		return -1;
	return WEXITSTATUS(rc);
}

}  // namespace

TEST(TRK_LoaderError, NamesTheMissingLibrary)
{
	TempDir dir;
	ASSERT_FALSE(dir.Path().empty());
	ASSERT_TRUE(WriteFile(dir.Path() + "/missing.c",
		"int trk_missing_sym(void){return 1;}\n"));
	ASSERT_TRUE(WriteFile(dir.Path() + "/victim.c",
		"extern int trk_missing_sym(void);\n"
		"int main(void){return trk_missing_sym();}\n"));
	ASSERT_EQ(Shell("gcc -shared -fPIC -o " + dir.Path()
		+ "/libtrk_g13_missing.so " + dir.Path() + "/missing.c"), 0);
	ASSERT_EQ(Shell("gcc -o " + dir.Path() + "/victim " + dir.Path()
		+ "/victim.c -L" + dir.Path()
		+ " -ltrk_g13_missing -Wl,-rpath," + dir.Path()), 0);
	ASSERT_EQ(::unlink((dir.Path() + "/libtrk_g13_missing.so").c_str()), 0);

	const char* before = std::getenv("LD_TRACE_LOADED_OBJECTS");
	const bool had = before != nullptr;
	const std::string saved = had ? before : "";

	std::string details;
	ASSERT_EQ(KansoLoaderErrorDetails((dir.Path() + "/victim").c_str(), details),
		B_OK);
	EXPECT_EQ(details, "libtrk_g13_missing.so");

	const char* after = std::getenv("LD_TRACE_LOADED_OBJECTS");
	if (had)
		EXPECT_STREQ(after, saved.c_str());
	else
		EXPECT_EQ(after, nullptr);
}

TEST(TRK_LoaderError, TextFileIsAnError)
{
	TempDir dir;
	ASSERT_FALSE(dir.Path().empty());
	const std::string note = dir.Path() + "/note.txt";
	ASSERT_TRUE(WriteFile(note, "not an elf\n"));
	ASSERT_EQ(::chmod(note.c_str(), 0644), 0);

	std::string details = "sentinel";
	EXPECT_EQ(KansoLoaderErrorDetails(note.c_str(), details), B_PERMISSION_DENIED);
	EXPECT_EQ(details, "sentinel");

	ASSERT_EQ(::chmod(note.c_str(), 0755), 0);
	details = "sentinel";
	EXPECT_EQ(KansoLoaderErrorDetails(note.c_str(), details), B_NOT_AN_EXECUTABLE);
	EXPECT_EQ(details, "sentinel");
}

TEST(TRK_LoaderError, ResolvedBinaryNamesNothing)
{
	std::string details = "sentinel";
	EXPECT_EQ(KansoLoaderErrorDetails("/bin/true", details), B_ERROR);
	EXPECT_EQ(details, "sentinel");
}
