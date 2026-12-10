#include "TeamOrder.h"

#include <Rect.h>
#include <WindowInfo.h>

#include <string.h>

#include <gtest/gtest.h>


TEST(WindowOrder, ClassifyActivateRestoreMinimizeIgnore)
{
	EXPECT_EQ(classify_window_action(B_BRING_TO_FRONT, false),
		kWindowActionActivate);
	EXPECT_EQ(classify_window_action(B_BRING_TO_FRONT, true),
		kWindowActionRestore);
	EXPECT_EQ(classify_window_action(B_MINIMIZE_WINDOW, false),
		kWindowActionMinimize);
	EXPECT_EQ(classify_window_action(B_MINIMIZE_WINDOW, true),
		kWindowActionMinimize);
	EXPECT_EQ(classify_window_action(99, false), kWindowActionIgnore);
	EXPECT_EQ(classify_window_action(99, true), kWindowActionIgnore);
}


TEST(WindowOrder, EachTeamOnceFrontToBack)
{
	team_id windows[] = {1, 1, 2, 1, 3, 2};
	team_id teams[8];
	memset(teams, 0, sizeof(teams));
	int32 count = collect_team_order(windows, 6, teams, 8);
	ASSERT_EQ(count, 3);
	EXPECT_EQ(teams[0], 1);
	EXPECT_EQ(teams[1], 2);
	EXPECT_EQ(teams[2], 3);
}


TEST(WindowOrder, FullBufferDropsLaterTeams)
{
	team_id windows[] = {4, 4, 5, 6};
	team_id teams[1] = {0};
	int32 count = collect_team_order(windows, 4, teams, 1);
	ASSERT_EQ(count, 1);
	EXPECT_EQ(teams[0], 4);
}


TEST(WindowOrder, NullAndEmptyLeaveTheBuffer)
{
	team_id teams[2] = {9, 8};
	EXPECT_EQ(collect_team_order(NULL, 1, teams, 2), 0);
	EXPECT_EQ(teams[0], 9);
	team_id windows[] = {1, 2};
	EXPECT_EQ(collect_team_order(windows, 0, teams, 2), 0);
	EXPECT_EQ(collect_team_order(windows, 2, NULL, 2), 0);
	EXPECT_EQ(collect_team_order(windows, 2, teams, 0), 0);
	EXPECT_EQ(teams[0], 9);
	EXPECT_EQ(teams[1], 8);
}
