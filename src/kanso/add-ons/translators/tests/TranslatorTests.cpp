#include <Bitmap.h>
#include <BitmapStream.h>
#include <DataIO.h>
#include <Directory.h>
#include <Entry.h>
#include <File.h>
#include <Path.h>
#include <TranslationUtils.h>
#include <TranslatorFormats.h>
#include <TranslatorRoster.h>

#include <gtest/gtest.h>

#include <cstdint>
#include <cstring>
#include <ostream>
#include <set>
#include <string>
#include <vector>

namespace {

BTranslatorRoster* gRoster = nullptr;

void ExpectOk(const char* what, status_t status) {
	EXPECT_EQ(B_OK, status) << what << " status " << static_cast<int>(status);
}

std::string Bytes(BPositionIO* io) {
	off_t end = io->Seek(0, SEEK_END);
	EXPECT_GE(end, static_cast<off_t>(0));
	EXPECT_EQ(static_cast<off_t>(0), io->Seek(0, SEEK_SET));
	std::string out(static_cast<size_t>(end < 0 ? 0 : end), '\0');
	if (end > 0) {
		ssize_t n = io->Read(&out[0], static_cast<size_t>(end));
		EXPECT_EQ(end, static_cast<off_t>(n));
	}
	return out;
}

int ChannelDelta(const uint8_t* a, const uint8_t* b, int32 bytes) {
	int delta = 0;
	for (int32 i = 0; i < bytes; i++) {
		int d = static_cast<int>(a[i]) - static_cast<int>(b[i]);
		if (d < 0)
			d = -d;
		if (d > delta)
			delta = d;
	}
	return delta;
}

// Compare the pixel bytes of two bitmaps. Padding past the row's pixels
// is ignored. Returns the largest absolute channel difference.
int BitmapDelta(const BBitmap* a, const BBitmap* b) {
	EXPECT_EQ(a->ColorSpace(), b->ColorSpace());
	EXPECT_EQ(a->Bounds().IntegerWidth(), b->Bounds().IntegerWidth());
	EXPECT_EQ(a->Bounds().IntegerHeight(), b->Bounds().IntegerHeight());
	if (a->ColorSpace() != b->ColorSpace())
		return 255;
	int32 width = a->Bounds().IntegerWidth() + 1;
	int32 height = a->Bounds().IntegerHeight() + 1;
	int32 bpp = 0;
	switch (a->ColorSpace()) {
		case B_RGB32:
		case B_RGBA32:
		case B_RGB32_BIG:
		case B_RGBA32_BIG:
			bpp = 4;
			break;
		case B_RGB24:
		case B_RGB24_BIG:
			bpp = 3;
			break;
		case B_CMAP8:
		case B_GRAY8:
			bpp = 1;
			break;
		default:
			ADD_FAILURE() << "unexpected color space " << a->ColorSpace();
			return 255;
	}
	int32 row = width * bpp;
	int worst = 0;
	for (int32 y = 0; y < height; y++) {
		const uint8_t* pa = static_cast<const uint8_t*>(a->Bits())
			+ y * a->BytesPerRow();
		const uint8_t* pb = static_cast<const uint8_t*>(b->Bits())
			+ y * b->BytesPerRow();
		int d = ChannelDelta(pa, pb, row);
		if (d > worst)
			worst = d;
	}
	return worst;
}

bool ModulePresent(const char* name) {
	BPath path;
	path.SetTo(KANSO_TRANSLATORS_DIR);
	path.Append(name);
	BEntry entry(path.Path());
	return entry.Exists();
}

// Identify() ranks every translator that accepts the bytes. A PPM or GIF
// fixture is also valid plain text, and the text translator's weight ties
// the image translator, so the winner depends on load order. The round trip
// has to ask for this module's own non-bitmap format.
uint32 NativeOutputType(const char* module) {
	translator_id* ids = nullptr;
	int32 count = 0;
	if (gRoster->GetAllTranslators(&ids, &count) != B_OK)
		return 0;
	uint32 type = 0;
	for (int32 i = 0; i < count && type == 0; i++) {
		entry_ref ref;
		if (gRoster->GetRefFor(ids[i], &ref) != B_OK)
			continue;
		if (strcmp(ref.name, module) != 0)
			continue;
		const translation_format* outputs = nullptr;
		int32 nOut = 0;
		if (gRoster->GetOutputFormats(ids[i], &outputs, &nOut) != B_OK)
			break;
		for (int32 format = 0; format < nOut; format++) {
			if (outputs[format].type != static_cast<uint32>(B_TRANSLATOR_BITMAP)) {
				type = outputs[format].type;
				break;
			}
		}
	}
	delete[] ids;
	return type;
}

BBitmap* TranslateFile(const char* path, translator_info* info) {
	BFile file(path, B_READ_ONLY);
	ExpectOk("open fixture", file.InitCheck());
	if (file.InitCheck() != B_OK)
		return nullptr;
	status_t status = gRoster->Identify(&file, nullptr, info);
	ExpectOk("identify", status);
	if (status != B_OK)
		return nullptr;
	EXPECT_NE(info->type, static_cast<uint32>(B_TRANSLATOR_BITMAP))
		<< path;
	file.Seek(0, SEEK_SET);
	BBitmap* bitmap = BTranslationUtils::GetBitmap(&file, gRoster);
	EXPECT_NE(bitmap, nullptr) << path;
	return bitmap;
}

}  // namespace

class TranslatorRosterTest : public ::testing::Test {
protected:
	static void SetUpTestSuite() {
		gRoster = new BTranslatorRoster();
		status_t status = gRoster->AddTranslators(KANSO_TRANSLATORS_DIR);
		ASSERT_EQ(B_OK, status) << static_cast<int>(status);
	}
	static void TearDownTestSuite() {
		delete gRoster;
		gRoster = nullptr;
	}
};

TEST_F(TranslatorRosterTest, LoadsEveryBuiltTranslator) {
	BDirectory dir(KANSO_TRANSLATORS_DIR);
	ASSERT_EQ(B_OK, dir.InitCheck());
	std::set<std::string> files;
	BEntry entry;
	while (dir.GetNextEntry(&entry) == B_OK) {
		char name[B_FILE_NAME_LENGTH];
		ASSERT_EQ(B_OK, entry.GetName(name));
		if (entry.IsFile())
			files.insert(name);
	}
	ASSERT_FALSE(files.empty());

	translator_id* ids = nullptr;
	int32 count = 0;
	ASSERT_EQ(B_OK, gRoster->GetAllTranslators(&ids, &count));
	std::set<std::string> loaded;
	for (int32 i = 0; i < count; i++) {
		const char* name = nullptr;
		const char* info = nullptr;
		int32 version = 0;
		ExpectOk("info", gRoster->GetTranslatorInfo(ids[i], &name, &info,
			&version));
		EXPECT_NE(name, nullptr);
		EXPECT_GT(strlen(name), 0u);
		const translation_format* inputs = nullptr;
		int32 nIn = 0;
		const translation_format* outputs = nullptr;
		int32 nOut = 0;
		ExpectOk("inputs", gRoster->GetInputFormats(ids[i], &inputs, &nIn));
		ExpectOk("outputs", gRoster->GetOutputFormats(ids[i], &outputs, &nOut));
		EXPECT_GT(nIn, 0);
		EXPECT_GT(nOut, 0);
		entry_ref ref;
		ExpectOk("ref", gRoster->GetRefFor(ids[i], &ref));
		loaded.insert(ref.name);
	}
	delete[] ids;
	EXPECT_EQ(files, loaded);
}

TEST_F(TranslatorRosterTest, StyledTextRoundTripUtf8) {
	if (!ModulePresent("STXTTranslator"))
		GTEST_SKIP() << "STXTTranslator was not built";

	const std::string text = "Hello\nUTF-8: äöü 日本語 café\n";
	BMallocIO plain;
	ASSERT_EQ(static_cast<ssize_t>(text.size()),
		plain.Write(text.data(), text.size()));
	plain.Seek(0, SEEK_SET);

	BMallocIO styled;
	status_t status = gRoster->Translate(&plain, nullptr, nullptr, &styled,
		B_STYLED_TEXT_FORMAT, B_TRANSLATOR_TEXT, "text/plain");
	ExpectOk("text to styled", status);
	ASSERT_GT(styled.Seek(0, SEEK_END), static_cast<off_t>(text.size()));

	styled.Seek(0, SEEK_SET);
	BMallocIO back;
	status = gRoster->Translate(&styled, nullptr, nullptr, &back,
		B_TRANSLATOR_TEXT, B_STYLED_TEXT_FORMAT, "text/x-vnd.Be-stxt");
	ExpectOk("styled to text", status);
	EXPECT_EQ(text, Bytes(&back));
}

TEST_F(TranslatorRosterTest, PngGetBitmap) {
	if (!ModulePresent("PNGTranslator"))
		GTEST_SKIP() << "PNGTranslator was not built";
	std::string path = std::string(KANSO_TRANSLATOR_FIXTURES) + "/sample.png";
	BFile file(path.c_str(), B_READ_ONLY);
	ASSERT_EQ(B_OK, file.InitCheck());
	BBitmap* bitmap = BTranslationUtils::GetBitmap(&file, gRoster);
	ASSERT_NE(bitmap, nullptr);
	EXPECT_EQ(7, bitmap->Bounds().IntegerWidth());
	EXPECT_EQ(7, bitmap->Bounds().IntegerHeight());
	const uint8_t* pixel = static_cast<const uint8_t*>(bitmap->Bits());
	// B_RGB32 / B_RGBA32 store bytes as B, G, R, pad/A. The fixture is red.
	EXPECT_EQ(0, pixel[0]);
	EXPECT_EQ(0, pixel[1]);
	EXPECT_EQ(255, pixel[2]);
	delete bitmap;
}

struct ImageCase {
	const char* file;
	const char* module;
	bool roundTrip;
	// WebP's default quality is 60, so a solid color can move a few
	// levels. Lossless translators stay at 0.
	int maxDelta;
};

void PrintTo(const ImageCase& item, std::ostream* os) {
	*os << item.file;
}

class ImageRoundTrip : public TranslatorRosterTest,
	public ::testing::WithParamInterface<ImageCase> {};

TEST_P(ImageRoundTrip, FixturePixels) {
	const ImageCase& item = GetParam();
	if (!ModulePresent(item.module))
		GTEST_SKIP() << item.module << " was not built";

	std::string path = std::string(KANSO_TRANSLATOR_FIXTURES) + "/" + item.file;
	translator_info info;
	BBitmap* first = TranslateFile(path.c_str(), &info);
	ASSERT_NE(first, nullptr);

	// HVIF only decodes. PCX's encoder is commented out upstream, so that
	// module publishes no format besides B_TRANSLATOR_BITMAP.
	uint32 outType = 0;
	if (item.roundTrip)
		outType = NativeOutputType(item.module);
	if (outType == 0) {
		if (first->Bounds().IntegerWidth() == 63
			&& first->Bounds().IntegerHeight() == 63) {
			const uint8_t* pixel = static_cast<const uint8_t*>(first->Bits())
				+ 32 * first->BytesPerRow() + 32 * 4;
			EXPECT_EQ(0, pixel[0]);
			EXPECT_EQ(0, pixel[1]);
			EXPECT_EQ(255, pixel[2]);
			EXPECT_EQ(255, pixel[3]);
		} else {
			const uint8_t* pixel = static_cast<const uint8_t*>(first->Bits());
			EXPECT_EQ(0, pixel[0]) << item.file;
			EXPECT_EQ(0, pixel[1]) << item.file;
			EXPECT_EQ(255, pixel[2]) << item.file;
		}
		delete first;
		return;
	}

	BBitmapStream stream(first);
	stream.Seek(0, SEEK_SET);
	BMallocIO encoded;
	status_t status = gRoster->Translate(&stream, nullptr, nullptr, &encoded,
		outType);
	BBitmap* owned = nullptr;
	ExpectOk("detach", stream.DetachBitmap(&owned));
	ExpectOk("encode", status);
	ASSERT_EQ(B_OK, status);
	encoded.Seek(0, SEEK_SET);
	BBitmap* second = BTranslationUtils::GetBitmap(&encoded, gRoster);
	ASSERT_NE(second, nullptr) << item.file;
	int delta = BitmapDelta(owned, second);
	EXPECT_LE(delta, item.maxDelta) << item.file;
	delete owned;
	delete second;
}

INSTANTIATE_TEST_SUITE_P(Images, ImageRoundTrip, ::testing::Values(
	ImageCase{"sample.bmp", "BMPTranslator", true, 0},
	ImageCase{"sample.ppm", "PPMTranslator", true, 0},
	ImageCase{"sample.tga", "TGATranslator", true, 0},
	ImageCase{"sample.gif", "GIFTranslator", true, 0},
	ImageCase{"sample.hvif", "HVIFTranslator", false, 0},
	ImageCase{"sample.ico", "ICOTranslator", true, 0},
	ImageCase{"sample.pcx", "PCXTranslator", true, 0},
	ImageCase{"sample.sgi", "SGITranslator", true, 0},
	ImageCase{"sample.psd", "PSDTranslator", true, 0},
	ImageCase{"sample.png", "PNGTranslator", true, 0},
	ImageCase{"sample.jpg", "JPEGTranslator", true, 0},
	ImageCase{"sample.tif", "TIFFTranslator", true, 0},
	ImageCase{"sample.webp", "WebPTranslator", true, 4}
));
