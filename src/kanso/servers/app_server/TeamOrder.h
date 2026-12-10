#ifndef TEAM_ORDER_H
#define TEAM_ORDER_H

#include <OS.h>

// Front-to-back window teams, each team once. Returns how many were written.
// teams holds maxTeams entries; further distinct teams are dropped.
int32 collect_team_order(const team_id* windowTeams, int32 windowCount,
	team_id* teams, int32 maxTeams);

// Desktop::WindowAction's decision for one token.
enum window_action_effect {
	kWindowActionIgnore = 0,
	kWindowActionActivate,
	kWindowActionMinimize,
	kWindowActionRestore
};

window_action_effect classify_window_action(int32 action, bool minimized);

#endif
