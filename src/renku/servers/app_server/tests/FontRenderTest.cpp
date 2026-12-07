#include "GlobalFontManager.h"
#include "Painter.h"
#include "RenderingBuffer.h"
#include "ServerFont.h"

#include <MessagePrivate.h>
#include <Region.h>

#include <gtest/gtest.h>

#include <sys/mount.h>
#include <unistd.h>

#include <cerrno>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

namespace {

const char* kCache = "/tmp/renku-noto-g15";
const char* kTag =
	"https://raw.githubusercontent.com/notofonts/notofonts.github.io/"
	"noto-monthly-release-2026.02.01/fonts/";

struct FaceFile {
	const char* name;
	const char* urlPath;
};

const FaceFile kFaces[] = {
	{"NotoSans-Regular.ttf", "NotoSans/hinted/ttf/NotoSans-Regular.ttf"},
	{"NotoSans-Bold.ttf", "NotoSans/hinted/ttf/NotoSans-Bold.ttf"},
	{"NotoSansMono-Regular.ttf",
		"NotoSansMono/hinted/ttf/NotoSansMono-Regular.ttf"},
};

bool
Download(const std::string& url, const std::filesystem::path& dest)
{
	std::filesystem::create_directories(dest.parent_path());
	std::string tmp = dest.string() + ".part";
	std::string cmd = "curl -fsSL -o '" + tmp + "' '" + url + "'";
	if (std::system(cmd.c_str()) != 0)
		return false;
	std::error_code error;
	auto size = std::filesystem::file_size(tmp, error);
	if (error || size < 1000)
		return false;
	std::filesystem::rename(tmp, dest);
	return true;
}

bool
CacheFaces()
{
	for (const FaceFile& face : kFaces) {
		std::filesystem::path dest =
			std::filesystem::path(kCache) / face.name;
		std::error_code error;
		auto size = std::filesystem::file_size(dest, error);
		if (!error && size > 1000)
			continue;
		if (!Download(std::string(kTag) + face.urlPath, dest)) {
			std::cerr << "font download failed: " << face.name << "\n";
			return false;
		}
	}
	return true;
}

// This binary is already multithreaded (library constructors), so
// unshare(CLONE_NEWUSER) returns EINVAL. Re-exec through a fresh
// unshare process. --propagation private keeps the tmpfs off the host.
bool
EnterFontNamespace(int argc, char** argv)
{
	const char* mark = std::getenv("RENKU_FONT_NS");
	if (mark != nullptr && mark[0] == '1')
		return true;
	std::vector<char*> args;
	args.push_back(const_cast<char*>("unshare"));
	args.push_back(const_cast<char*>("--user"));
	args.push_back(const_cast<char*>("--map-root-user"));
	args.push_back(const_cast<char*>("--mount"));
	args.push_back(const_cast<char*>("--propagation"));
	args.push_back(const_cast<char*>("private"));
	args.push_back(argv[0]);
	for (int i = 1; i < argc; i++)
		args.push_back(argv[i]);
	args.push_back(nullptr);
	setenv("RENKU_FONT_NS", "1", 1);
	execvp("unshare", args.data());
	std::cerr << "exec unshare failed: " << errno << "\n";
	return false;
}

// Hide the host font tree. The three Noto files then sit where
// find_directory(B_BEOS_FONTS_DIRECTORY) + "ttfonts" looks.
bool
MountFontTree()
{
	if (mount("tmpfs", "/usr/share", "tmpfs", 0, "") != 0) {
		std::cerr << "mount /usr/share failed: " << errno << "\n";
		return false;
	}
	std::filesystem::create_directories("/usr/share/renku/fonts/ttfonts");
	for (const FaceFile& face : kFaces) {
		std::filesystem::copy_file(
			std::filesystem::path(kCache) / face.name,
			std::filesystem::path("/usr/share/renku/fonts/ttfonts") / face.name,
			std::filesystem::copy_options::overwrite_existing);
	}
	setenv("HOME", "/tmp/renku-font-home", 1);
	setenv("XDG_DATA_HOME", "/tmp/renku-font-data", 1);
	setenv("XDG_CONFIG_HOME", "/tmp/renku-font-config", 1);
	setenv("XDG_CACHE_HOME", "/tmp/renku-font-cache", 1);
	setenv("XDG_STATE_HOME", "/tmp/renku-font-state", 1);
	std::filesystem::create_directories("/tmp/renku-font-data");
	return true;
}

class MemBuffer : public RenderingBuffer {
public:
	MemBuffer(uint32 width, uint32 height)
		: fWidth(width),
		  fHeight(height),
		  fStride(width * 4),
		  fBits(static_cast<size_t>(width) * height * 4, 255)
	{
	}

	status_t InitCheck() const override { return B_OK; }
	color_space ColorSpace() const override { return B_RGBA32; }
	void* Bits() const override
	{
		return const_cast<uint8*>(fBits.data());
	}
	uint32 BytesPerRow() const override { return fStride; }
	uint32 Width() const override { return fWidth; }
	uint32 Height() const override { return fHeight; }

	int InkRight() const
	{
		int right = -1;
		for (uint32 y = 0; y < fHeight; y++) {
			const uint8* row = fBits.data() + static_cast<size_t>(y) * fStride;
			for (uint32 x = 0; x < fWidth; x++) {
				const uint8* pixel = row + static_cast<size_t>(x) * 4;
				if ((pixel[0] != 255 || pixel[1] != 255 || pixel[2] != 255
						|| pixel[3] != 255)
					&& static_cast<int>(x) > right) {
					right = static_cast<int>(x);
				}
			}
		}
		return right;
	}

private:
	uint32 fWidth;
	uint32 fHeight;
	uint32 fStride;
	std::vector<uint8> fBits;
};

int
InkOf(const ServerFont& font, const char* text)
{
	MemBuffer buffer(480, 64);
	Painter painter;
	painter.AttachToBuffer(&buffer);
	BRegion clip(BRect(0, 0, buffer.Width() - 1, buffer.Height() - 1));
	painter.ConstrainClipping(&clip);
	rgb_color black = {0, 0, 0, 255};
	painter.SetHighColor(black);
	painter.SetFont(font);
	painter.DrawString(text, static_cast<uint32>(std::strlen(text)),
		BPoint(4, 46), nullptr, nullptr);
	return buffer.InkRight();
}

const char*
BaseName(const char* path)
{
	const char* slash = std::strrchr(path, '/');
	return slash != nullptr ? slash + 1 : path;
}

}  // namespace

TEST(NotoFonts, DefaultsAndRender)
{
	BMessage::Private::StaticInit();
	gFontManager = new GlobalFontManager();
	ASSERT_EQ(gFontManager->InitCheck(), B_OK);
	ASSERT_TRUE(gFontManager->IsLocked());

	FontFamily* sans = gFontManager->GetFamily("Noto Sans");
	ASSERT_NE(sans, nullptr);
	EXPECT_NE(sans->GetStyle("Book"), nullptr);
	EXPECT_NE(sans->GetStyle("Bold"), nullptr);
	FontFamily* mono = gFontManager->GetFamily("Noto Sans Mono");
	ASSERT_NE(mono, nullptr);
	EXPECT_NE(mono->GetStyle("Regular"), nullptr);
	EXPECT_EQ(gFontManager->GetStyle("Noto Sans Thai", "Regular"), nullptr);

	const ServerFont* plain = gFontManager->DefaultPlainFont();
	const ServerFont* bold = gFontManager->DefaultBoldFont();
	const ServerFont* fixed = gFontManager->DefaultFixedFont();
	ASSERT_NE(plain, nullptr);
	ASSERT_NE(bold, nullptr);
	ASSERT_NE(fixed, nullptr);
	EXPECT_STREQ(plain->Family(), "Noto Sans");
	EXPECT_STREQ(BaseName(plain->Path()), "NotoSans-Regular.ttf");
	EXPECT_STREQ(bold->Family(), "Noto Sans");
	EXPECT_STREQ(BaseName(bold->Path()), "NotoSans-Bold.ttf");
	EXPECT_STREQ(fixed->Family(), "Noto Sans Mono");
	EXPECT_STREQ(BaseName(fixed->Path()), "NotoSansMono-Regular.ttf");

	int shortInk = InkOf(*plain, "Renku");
	int longInk = InkOf(*plain, "Renku Renku");
	EXPECT_GT(shortInk, 0);
	EXPECT_GT(longInk, shortInk);

	float shortWidth = plain->StringWidth("Renku", 5, nullptr);
	float longWidth = plain->StringWidth("Renku Renku", 12, nullptr);
	EXPECT_GT(shortWidth, 0);
	EXPECT_GT(longWidth, shortWidth);
}

int
main(int argc, char** argv)
{
	bool listing = false;
	for (int i = 1; i < argc; i++) {
		if (std::strcmp(argv[i], "--gtest_list_tests") == 0)
			listing = true;
	}
	if (!listing) {
		if (!EnterFontNamespace(argc, argv))
			return 1;
		if (!CacheFaces() || !MountFontTree())
			return 1;
	}
	::testing::InitGoogleTest(&argc, argv);
	return RUN_ALL_TESTS();
}
