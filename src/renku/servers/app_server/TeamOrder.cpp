#include "TeamOrder.h"

#include <Rect.h>
#include <OS.h>
#include <WindowInfo.h>


int32
collect_team_order(const team_id* windowTeams, int32 windowCount,
	team_id* teams, int32 maxTeams)
{
	if (windowTeams == NULL || teams == NULL || windowCount <= 0
		|| maxTeams <= 0) {
		return 0;
	}

	int32 count = 0;
	for (int32 i = 0; i < windowCount; i++) {
		team_id team = windowTeams[i];
		bool found = false;
		for (int32 j = 0; j < count; j++) {
			if (teams[j] == team) {
				found = true;
				break;
			}
		}
		if (found)
			continue;
		if (count >= maxTeams)
			break;
		teams[count++] = team;
	}
	return count;
}


window_action_effect
classify_window_action(int32 action, bool minimized)
{
	if (action == B_BRING_TO_FRONT && !minimized)
		return kWindowActionActivate;
	if (action == B_BRING_TO_FRONT)
		return kWindowActionRestore;
	if (action == B_MINIMIZE_WINDOW)
		return kWindowActionMinimize;
	return kWindowActionIgnore;
}
