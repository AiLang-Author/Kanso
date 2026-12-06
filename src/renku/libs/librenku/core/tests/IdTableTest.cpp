#include "core/IdTable.h"

#include <atomic>
#include <set>
#include <thread>
#include <vector>

#include <gtest/gtest.h>

extern "C" int __libc_argc;
extern "C" char** __libc_argv;

namespace {

struct Obj {
	int value;
	bool deleted = false;
};

TEST(IdTable, AddLookupRemove)
{
	renku::IdTable<Obj> table;
	int32_t id = table.Add(std::make_shared<Obj>(Obj{7}));
	ASSERT_GT(id, 0);
	ASSERT_NE(table.Lookup(id), nullptr);
	EXPECT_EQ(table.Lookup(id)->value, 7);
	EXPECT_NE(table.Remove(id), nullptr);
	EXPECT_EQ(table.Lookup(id), nullptr);
	EXPECT_EQ(table.Remove(id), nullptr);
}

TEST(IdTable, IdsNotReusedImmediately)
{
	renku::IdTable<Obj> table;
	int32_t a = table.Add(std::make_shared<Obj>(Obj{1}));
	table.Remove(a);
	int32_t b = table.Add(std::make_shared<Obj>(Obj{2}));
	EXPECT_NE(a, b);
}

TEST(IdTable, LookupKeepsObjectAliveAfterRemove)
{
	renku::IdTable<Obj> table;
	int32_t id = table.Add(std::make_shared<Obj>(Obj{3}));
	std::shared_ptr<Obj> held = table.Lookup(id);
	std::shared_ptr<Obj> removed = table.Remove(id);
	removed->deleted = true;
	removed.reset();
	ASSERT_NE(held, nullptr);
	EXPECT_TRUE(held->deleted);
	EXPECT_EQ(held->value, 3);
}

TEST(IdTable, AddWithIdRejectsDuplicatesAndNonPositive)
{
	renku::IdTable<Obj> table;
	EXPECT_TRUE(table.AddWithId(42, std::make_shared<Obj>(Obj{1})));
	EXPECT_FALSE(table.AddWithId(42, std::make_shared<Obj>(Obj{2})));
	EXPECT_FALSE(table.AddWithId(0, std::make_shared<Obj>(Obj{3})));
	EXPECT_FALSE(table.AddWithId(-5, std::make_shared<Obj>(Obj{4})));
}

TEST(IdTable, NextAfterIteratesInOrderWithFilter)
{
	renku::IdTable<Obj> table;
	for (int i = 0; i < 5; i++)
		table.Add(std::make_shared<Obj>(Obj{i}));
	int32_t cookie = 0;
	std::vector<int> seen;
	while (auto obj = table.NextAfter(&cookie,
			[](const Obj& o) { return o.value % 2 == 0; }))
		seen.push_back(obj->value);
	EXPECT_EQ(seen, (std::vector<int>{0, 2, 4}));
}

TEST(IdTable, ConcurrentAddsGiveUniqueIds)
{
	renku::IdTable<Obj> table;
	constexpr int kThreads = 8;
	constexpr int kPerThread = 2000;
	std::vector<std::vector<int32_t>> ids(kThreads);
	std::vector<std::thread> threads;
	for (int t = 0; t < kThreads; t++) {
		threads.emplace_back([&, t] {
			for (int i = 0; i < kPerThread; i++)
				ids[t].push_back(table.Add(std::make_shared<Obj>(Obj{i})));
		});
	}
	for (auto& th : threads)
		th.join();
	std::set<int32_t> all;
	for (auto& v : ids)
		all.insert(v.begin(), v.end());
	EXPECT_EQ(all.size(), size_t(kThreads * kPerThread));
	EXPECT_EQ(all.count(-1), 0u);
}

TEST(ProcessArgs, CapturedAtLoad)
{
	ASSERT_GE(__libc_argc, 1);
	ASSERT_NE(__libc_argv, nullptr);
	ASSERT_NE(__libc_argv[0], nullptr);
	EXPECT_NE(std::string(__libc_argv[0]).find("librenku_tests"), std::string::npos);
}

}  // namespace
