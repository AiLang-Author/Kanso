#include "repl_paths.h"

#include <Archivable.h>
#include <Entry.h>
#include <Message.h>
#include <Shelf.h>
#include <View.h>
#include <image.h>

#include <gtest/gtest.h>

#include <cstdio>
#include <cstring>
#include <string>

#include <stdlib.h>
#include <unistd.h>

// The loading executable exports this. Without -Bsymbolic-functions the
// probe module's repl_clash_call would land here and return 1.
extern "C" int
repl_clash_marker()
{
	return 1;
}

namespace {

std::string
canonical(const char* path)
{
	char buf[PATH_MAX];
	if (realpath(path, buf) == nullptr)
		return path;
	return buf;
}

image_id
load_probe()
{
	return load_add_on(REPL_PROBE);
}

}  // namespace

TEST(REPL, LoadAppModuleNamesTheExecutable)
{
	image_id id = load_probe();
	ASSERT_GT(id, 0) << "load " << REPL_PROBE;

	image_info info;
	ASSERT_EQ(get_image_info(id, &info), B_OK);
	EXPECT_EQ(info.type, B_ADD_ON_IMAGE);
	EXPECT_EQ(canonical(info.name), canonical(REPL_PROBE));

	void* symbol = nullptr;
	EXPECT_EQ(get_image_symbol(id, "repl_archive_view", B_SYMBOL_TYPE_TEXT,
		&symbol), B_OK);
	EXPECT_NE(symbol, nullptr);
	EXPECT_EQ(unload_add_on(id), B_OK);
}

TEST(REPL, PieWithoutModuleIsNotAnExecutable)
{
	image_id id = load_add_on(REPL_BARE);
	EXPECT_EQ(id, static_cast<image_id>(B_NOT_AN_EXECUTABLE));
}

TEST(REPL, SymbolBindsInsideModule)
{
	EXPECT_EQ(repl_clash_marker(), 1);

	image_id id = load_probe();
	ASSERT_GT(id, 0);

	using call_fn = int (*)();
	void* symbol = nullptr;
	ASSERT_EQ(get_image_symbol(id, "repl_clash_call", B_SYMBOL_TYPE_TEXT,
		&symbol), B_OK);
	// The module's own marker returns 2. The executable's returns 1.
	EXPECT_EQ(reinterpret_cast<call_fn>(symbol)(), 2);

	symbol = nullptr;
	ASSERT_EQ(get_image_symbol(id, "repl_clash_marker", B_SYMBOL_TYPE_TEXT,
		&symbol), B_OK);
	EXPECT_EQ(reinterpret_cast<call_fn>(symbol)(), 2);
	EXPECT_EQ(repl_clash_marker(), 1);
	EXPECT_EQ(unload_add_on(id), B_OK);
}

TEST(REPL, InstantiateArchivedView)
{
	image_id id = load_probe();
	ASSERT_GT(id, 0);

	using archive_fn = status_t (*)(BMessage*);
	void* symbol = nullptr;
	ASSERT_EQ(get_image_symbol(id, "repl_archive_view", B_SYMBOL_TYPE_TEXT,
		&symbol), B_OK);

	BMessage archive;
	ASSERT_EQ(reinterpret_cast<archive_fn>(symbol)(&archive), B_OK);

	const char* class_name = nullptr;
	ASSERT_EQ(archive.FindString("class", &class_name), B_OK);
	EXPECT_STREQ(class_name, "ReplProbeView");

	BArchivable* object = instantiate_object(&archive);
	ASSERT_NE(object, nullptr);
	BView* view = static_cast<BView*>(object);
	EXPECT_STREQ(view->Name(), "repl_probe_view");
	delete object;
	EXPECT_EQ(unload_add_on(id), B_OK);
}

TEST(REPL, ShelfKeepsReplicant)
{
	image_id id = load_probe();
	ASSERT_GT(id, 0);

	using archive_fn = status_t (*)(BMessage*);
	void* symbol = nullptr;
	ASSERT_EQ(get_image_symbol(id, "repl_archive_view", B_SYMBOL_TYPE_TEXT,
		&symbol), B_OK);

	char tmpl[] = "/tmp/replshelfXXXXXX";
	int fd = mkstemp(tmpl);
	ASSERT_GE(fd, 0);
	close(fd);

	entry_ref ref;
	ASSERT_EQ(get_ref_for_path(tmpl, &ref), B_OK);

	BView* container = new BView(BRect(0, 0, 200, 80), "shelf",
		B_FOLLOW_NONE, 0);
	BShelf* shelf = new BShelf(&ref, container, false);
	BMessage* archived = new BMessage();
	ASSERT_EQ(reinterpret_cast<archive_fn>(symbol)(archived), B_OK);
	status_t added = shelf->AddReplicant(archived, BPoint(4, 6));
	if (added != B_OK)
		delete archived;
	ASSERT_EQ(added, B_OK);
	EXPECT_EQ(shelf->CountReplicants(), 1);
	delete shelf;

	BView* again = new BView(BRect(0, 0, 200, 80), "shelf",
		B_FOLLOW_NONE, 0);
	BShelf* fresh = new BShelf(&ref, again, false);
	ASSERT_EQ(fresh->CountReplicants(), 1);
	BView* view = nullptr;
	ASSERT_NE(fresh->ReplicantAt(0, &view), nullptr);
	ASSERT_NE(view, nullptr);
	EXPECT_STREQ(view->Name(), "repl_probe_view");
	delete fresh;
	delete again;
	delete container;
	unlink(tmpl);
	EXPECT_EQ(unload_add_on(id), B_OK);
}

TEST(REPL, DeskbarItemAddOnExportsInstantiate)
{
	image_id id = load_add_on(REPL_ITEM);
	ASSERT_GT(id, 0) << REPL_ITEM;

	using item_fn = void* (*)(float, float);
	void* symbol = nullptr;
	ASSERT_EQ(get_image_symbol(id, "instantiate_deskbar_item",
		B_SYMBOL_TYPE_TEXT, &symbol), B_OK);
	void* item = reinterpret_cast<item_fn>(symbol)(16.0f, 16.0f);
	EXPECT_NE(item, nullptr);
	EXPECT_EQ(unload_add_on(id), B_OK);
}
