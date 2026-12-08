#include "ProcSwaps.h"

#include <gtest/gtest.h>


TEST(APPS2_VirtualMemory, ProcSwapsParser)
{
	const char* text =
		"Filename\t\t\t\tType\t\tSize\tUsed\tPriority\n"
		"/dev/sda2                               partition\t2097148\t1024\t-2\n"
		"/swap file/here                        file\t1024\t0\t1\n"
		"not enough\n"
		"weird stuff here no numbers at end\n"
		"/dev/null                               file\tnope\t0\t1\n";

	std::vector<ProcSwap> rows = parse_proc_swaps(text);
	ASSERT_EQ(rows.size(), 2u);

	EXPECT_EQ(rows[0].filename, "/dev/sda2");
	EXPECT_EQ(rows[0].type, "partition");
	EXPECT_EQ(rows[0].sizeKiB, 2097148u);
	EXPECT_EQ(rows[0].usedKiB, 1024u);
	EXPECT_EQ(rows[0].priority, -2);

	EXPECT_EQ(rows[1].filename, "/swap file/here");
	EXPECT_EQ(rows[1].type, "file");
	EXPECT_EQ(rows[1].sizeKiB, 1024u);
	EXPECT_EQ(rows[1].usedKiB, 0u);
	EXPECT_EQ(rows[1].priority, 1);
}


TEST(APPS2_VirtualMemory, EmptyAndHeaderOnly)
{
	EXPECT_TRUE(parse_proc_swaps("").empty());
	EXPECT_TRUE(parse_proc_swaps("Filename Type Size Used Priority\n").empty());
}
