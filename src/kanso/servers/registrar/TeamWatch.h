#pragma once

// Watches registered teams (PIDs) with pidfd. A readable pidfd means the
// process has exited; the zombie stays until the parent waitpid()s.

#include <OS.h>
#include <SupportDefs.h>

class TeamWatch {
public:
								TeamWatch();
								~TeamWatch();

			status_t			Start(void (*callback)(team_id team, void* user),
									void* user);
			status_t			Watch(team_id team);
			status_t			Unwatch(team_id team);
			void				Stop();

private:
			struct State;
			static void*		_Thread(void* state);

			State*				fState;
};
