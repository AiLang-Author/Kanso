#include "l4_test_addon_path.h"
#include "core/tests/TestPaths.h"
#include "image/kanso_static_addon.h"

#include <image.h>

#include <fcntl.h>
#include <stdlib.h>
#include <unistd.h>

#include <cstdio>
#include <cstring>
#include <string>

#include <gtest/gtest.h>

namespace {

std::string
read_file(const std::string& path)
{
	FILE* file = fopen(path.c_str(), "r");
	if (file == nullptr)
		return {};
	std::string out;
	char buf[64];
	size_t n = 0;
	while ((n = fread(buf, 1, sizeof(buf), file)) > 0)
		out.append(buf, n);
	fclose(file);
	return out;
}

std::string
make_log()
{
	char tmpl[] = "/tmp/l4addonXXXXXX";
	int fd = mkstemp(tmpl);
	if (fd >= 0)
		close(fd);
	return tmpl;
}

}  // namespace

TEST(L4Image, AddOnHooksAndSymbolTypes)
{
	std::string log = make_log();
	setenv("L4_ADDON_LOG", log.c_str(), 1);

	image_id id = load_add_on(TestPath(L4_TEST_ADDON).c_str());
	ASSERT_GT(id, 0) << "load " << TestPath(L4_TEST_ADDON);
	EXPECT_EQ(read_file(log), "CBA");

	image_info info;
	ASSERT_EQ(get_image_info(id, &info), B_OK);
	EXPECT_EQ(info.type, B_ADD_ON_IMAGE);
	EXPECT_NE(strstr(info.name, "l4_test_addon"), nullptr);

	void* text = nullptr;
	void* data = nullptr;
	EXPECT_EQ(get_image_symbol(id, "l4_text_symbol", B_SYMBOL_TYPE_TEXT, &text),
		B_OK);
	EXPECT_EQ(get_image_symbol(id, "l4_text_symbol", B_SYMBOL_TYPE_DATA, &text),
		B_OK);
	EXPECT_EQ(get_image_symbol(id, "l4_data_symbol", B_SYMBOL_TYPE_TEXT, &data),
		B_BAD_VALUE);
	EXPECT_EQ(get_image_symbol(id, "l4_data_symbol", B_SYMBOL_TYPE_DATA, &data),
		B_OK);
	EXPECT_EQ(get_image_symbol(id, "l4_data_symbol", B_SYMBOL_TYPE_ANY, &data),
		B_OK);
	EXPECT_EQ(get_image_symbol(id, "l4_missing_symbol", B_SYMBOL_TYPE_ANY, &text),
		B_ENTRY_NOT_FOUND);
	EXPECT_EQ(get_image_symbol(id, "initialize_before", B_SYMBOL_TYPE_TEXT, &text),
		B_BAD_VALUE);
	ASSERT_NE(text, nullptr);
	EXPECT_EQ(reinterpret_cast<int (*)()>(text)(), 42);
	ASSERT_NE(data, nullptr);
	EXPECT_EQ(*static_cast<int*>(data), 7);

	bool found = false;
	void* nth = nullptr;
	for (int32 n = 0; n < 10000; n++) {
		char name[128];
		int32 length = static_cast<int32>(sizeof(name));
		int32 type = 0;
		void* location = nullptr;
		status_t status = get_nth_image_symbol(id, n, name, &length, &type,
			&location);
		if (status == B_BAD_INDEX)
			break;
		ASSERT_EQ(status, B_OK);
		if (strcmp(name, "l4_text_symbol") == 0) {
			found = true;
			nth = location;
			EXPECT_EQ(type, B_SYMBOL_TYPE_TEXT);
		}
	}
	EXPECT_TRUE(found);
	EXPECT_EQ(nth, text);

	int32 ignored = 0;
	void* any = nullptr;
	EXPECT_EQ(get_nth_image_symbol(id, 0, nullptr, nullptr, &ignored, &any), B_OK);

	image_id again = load_add_on(TestPath(L4_TEST_ADDON).c_str());
	EXPECT_EQ(again, id);
	EXPECT_EQ(unload_add_on(id), B_OK);
	EXPECT_EQ(get_image_symbol(id, "l4_text_symbol", B_SYMBOL_TYPE_TEXT, &text),
		B_OK);
	EXPECT_EQ(unload_add_on(id), B_OK);
	EXPECT_EQ(read_file(log), "CBAbaD");
	EXPECT_EQ(get_image_info(id, &info), B_ENTRY_NOT_FOUND);
	EXPECT_EQ(unload_add_on(id), B_BAD_IMAGE_ID);

	unsetenv("L4_ADDON_LOG");
	unlink(log.c_str());
}

TEST(L4Image, LoadErrorsAndDiscoveredImages)
{
	EXPECT_EQ(load_add_on(nullptr), B_BAD_VALUE);
	EXPECT_LT(load_add_on("/no/such/l4_addon_missing.so"), 0);
	EXPECT_EQ(load_add_on("/no/such/l4_addon_missing.so"), B_MISSING_LIBRARY);

	char tmpl[] = "/tmp/l4notelfXXXXXX";
	int fd = mkstemp(tmpl);
	ASSERT_GE(fd, 0);
	ssize_t wrote = write(fd, "not an elf", 10);
	(void)wrote;
	close(fd);
	EXPECT_EQ(load_add_on(tmpl), B_NOT_AN_EXECUTABLE);
	unlink(tmpl);

	bool saw_app = false;
	int32 cookie = 0;
	image_info info;
	image_id first = -1;
	while (get_next_image_info(B_CURRENT_TEAM, &cookie, &info) == B_OK) {
		if (first < 0)
			first = info.id;
		if (info.type == B_APP_IMAGE)
			saw_app = true;
	}
	EXPECT_TRUE(saw_app);
	ASSERT_GT(first, 0);
	EXPECT_EQ(get_image_info(first, &info), B_OK);
	EXPECT_EQ(unload_add_on(first), B_BAD_VALUE);
	EXPECT_EQ(get_next_image_info(99, &cookie, &info), B_BAD_TEAM_ID);
}

namespace {

int g_static_value = 3;
std::string g_static_log;

int
l4_static_text()
{
	return 9;
}

status_t
l4_static_lookup(const char* name, kanso_static_symbol* out)
{
	if (strcmp(name, "l4_static_text") == 0) {
		out->address = reinterpret_cast<void*>(&l4_static_text);
		out->type = B_SYMBOL_TYPE_TEXT;
		return B_OK;
	}
	if (strcmp(name, "l4_static_value") == 0) {
		out->address = &g_static_value;
		out->type = B_SYMBOL_TYPE_DATA;
		return B_OK;
	}
	if (strcmp(name, "initialize_before") == 0) {
		out->address = reinterpret_cast<void*>(
			+[](image_id) { g_static_log.push_back('B'); });
		out->type = B_SYMBOL_TYPE_TEXT;
		return B_OK;
	}
	if (strcmp(name, "initialize_after") == 0) {
		out->address = reinterpret_cast<void*>(
			+[](image_id) { g_static_log.push_back('A'); });
		out->type = B_SYMBOL_TYPE_TEXT;
		return B_OK;
	}
	if (strcmp(name, "terminate_before") == 0) {
		out->address = reinterpret_cast<void*>(
			+[](image_id) { g_static_log.push_back('b'); });
		out->type = B_SYMBOL_TYPE_TEXT;
		return B_OK;
	}
	if (strcmp(name, "terminate_after") == 0) {
		out->address = reinterpret_cast<void*>(
			+[](image_id) { g_static_log.push_back('a'); });
		out->type = B_SYMBOL_TYPE_TEXT;
		return B_OK;
	}
	return B_ENTRY_NOT_FOUND;
}

}  // namespace

TEST(L4Image, StaticRegistry)
{
	g_static_log.clear();
	kanso_register_static_add_on("l4static", l4_static_lookup);
	image_id id = load_add_on("/tmp/unused/l4static");
	ASSERT_GT(id, 0);
	EXPECT_EQ(g_static_log, "BA");

	void* text = nullptr;
	void* data = nullptr;
	EXPECT_EQ(get_image_symbol(id, "l4_static_text", B_SYMBOL_TYPE_TEXT, &text),
		B_OK);
	EXPECT_EQ(get_image_symbol(id, "l4_static_text", B_SYMBOL_TYPE_DATA, &text),
		B_OK);
	EXPECT_EQ(get_image_symbol(id, "l4_static_value", B_SYMBOL_TYPE_TEXT, &data),
		B_BAD_VALUE);
	EXPECT_EQ(get_image_symbol(id, "l4_static_value", B_SYMBOL_TYPE_DATA, &data),
		B_OK);
	EXPECT_EQ(reinterpret_cast<int (*)()>(text)(), 9);
	EXPECT_EQ(*static_cast<int*>(data), 3);
	EXPECT_EQ(get_nth_image_symbol(id, 0, nullptr, nullptr, nullptr, nullptr),
		B_BAD_INDEX);

	EXPECT_EQ(unload_add_on(id), B_OK);
	EXPECT_EQ(g_static_log, "BAba");
	kanso_register_static_add_on("l4static", nullptr);
}
