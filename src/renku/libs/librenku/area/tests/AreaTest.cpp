#include "area/renku_area.h"

#include <OS.h>

#include <sys/mman.h>
#include <sys/resource.h>
#include <unistd.h>

#include <cstdint>

#include <gtest/gtest.h>

namespace {

bool
reserve_hole(size_t bytes, void*& base)
{
	void* mapped = mmap(nullptr, bytes, PROT_NONE,
		MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
	if (mapped == MAP_FAILED)
		return false;
	if (munmap(mapped, bytes) != 0)
		return false;
	base = mapped;
	return true;
}

}  // namespace

TEST(L4Area, CloneResizeExactAndInterior)
{
	const size_t page = B_PAGE_SIZE;
	void* hole = nullptr;
	ASSERT_TRUE(reserve_hole(page * 8, hole));

	void* addr = hole;
	area_id id = create_area("l4-area", &addr, B_EXACT_ADDRESS, page, B_NO_LOCK,
		B_READ_AREA | B_WRITE_AREA);
	ASSERT_GT(id, 0);
	EXPECT_EQ(addr, hole);

	void* conflict = hole;
	area_id blocked = create_area("l4-conflict", &conflict, B_EXACT_ADDRESS, page,
		B_NO_LOCK, B_READ_AREA | B_WRITE_AREA);
	EXPECT_EQ(blocked, B_BAD_VALUE);

	EXPECT_EQ(create_area("bad-size", &addr, B_ANY_ADDRESS, page + 1, B_NO_LOCK,
		B_READ_AREA), B_BAD_VALUE);
	EXPECT_EQ(create_area("contig", &addr, B_ANY_ADDRESS, page, B_CONTIGUOUS,
		B_READ_AREA), B_NOT_SUPPORTED);

	ASSERT_EQ(resize_area(id, page * 4), B_OK);
	area_info info;
	ASSERT_EQ(get_area_info(id, &info), B_OK);
	EXPECT_EQ(info.address, hole);
	EXPECT_EQ(info.size, page * 4);
	EXPECT_EQ(info.area, id);

	EXPECT_EQ(area_for(static_cast<char*>(hole) + 100), id);
	EXPECT_EQ(area_for(static_cast<char*>(hole) + page * 4 - 1), id);
	EXPECT_EQ(area_for(static_cast<char*>(hole) + page * 4), B_ERROR);

	void* clone_addr = nullptr;
	area_id clone = clone_area("l4-clone", &clone_addr, B_ANY_ADDRESS,
		B_READ_AREA | B_WRITE_AREA, id);
	ASSERT_GT(clone, 0);
	ASSERT_NE(clone_addr, nullptr);
	*static_cast<int*>(addr) = 42;
	EXPECT_EQ(*static_cast<int*>(clone_addr), 42);
	*static_cast<int*>(clone_addr) = 7;
	EXPECT_EQ(*static_cast<int*>(addr), 7);

	EXPECT_EQ(find_area("l4-clone"), clone);
	EXPECT_EQ(find_area("missing-area"), B_NAME_NOT_FOUND);
	EXPECT_EQ(clone_area("nope", &clone_addr, B_ANY_ADDRESS, B_READ_AREA, 999999),
		B_BAD_VALUE);

	void* hint = static_cast<char*>(hole) + page * 4;
	area_id based = create_area("l4-base", &hint, B_BASE_ADDRESS, page,
		B_LAZY_LOCK, B_READ_AREA | B_WRITE_AREA);
	if (based > 0) {
		EXPECT_GE(reinterpret_cast<uintptr_t>(hint),
			reinterpret_cast<uintptr_t>(hole) + page * 4);
		delete_area(based);
	}

	int fd = renku_area_fd(id);
	EXPECT_GE(fd, 0);
	void* imported_addr = nullptr;
	area_id imported = renku_area_import(fd, "l4-import", &imported_addr,
		B_ANY_ADDRESS, B_READ_AREA | B_WRITE_AREA);
	ASSERT_GT(imported, 0);
	EXPECT_EQ(*static_cast<int*>(imported_addr), 7);
	delete_area(imported);

	EXPECT_EQ(set_area_protection(id, B_READ_AREA), B_OK);
	ASSERT_EQ(get_area_info(id, &info), B_OK);
	EXPECT_EQ(info.protection & B_READ_AREA, B_READ_AREA);
	EXPECT_EQ(info.protection & B_WRITE_AREA, 0u);

	EXPECT_EQ(delete_area(clone), B_OK);
	EXPECT_EQ(delete_area(id), B_OK);
	EXPECT_EQ(area_for(hole), B_ERROR);
	EXPECT_EQ(delete_area(id), B_BAD_VALUE);

	void* locked = nullptr;
	area_id full = create_area("l4-full", &locked, B_ANY_ADDRESS, page,
		B_FULL_LOCK, B_READ_AREA | B_WRITE_AREA);
	if (full >= 0) {
		EXPECT_EQ(delete_area(full), B_OK);
	} else {
		EXPECT_LT(full, 0);
		EXPECT_EQ(area_for(locked), B_ERROR);
	}
}

TEST(L4Area, NextAreaInfo)
{
	void* addr = nullptr;
	area_id id = create_area("l4-next", &addr, B_ANY_ADDRESS, B_PAGE_SIZE,
		B_NO_LOCK, B_READ_AREA | B_WRITE_AREA | B_CLONEABLE_AREA);
	ASSERT_GT(id, 0);
	bool saw = false;
	ssize_t cookie = 0;
	area_info info;
	while (get_next_area_info(B_CURRENT_TEAM, &cookie, &info) == B_OK) {
		if (info.area == id)
			saw = true;
	}
	EXPECT_TRUE(saw);
	EXPECT_EQ(get_next_area_info(99, &cookie, &info), B_BAD_TEAM_ID);
	delete_area(id);
}
