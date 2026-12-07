/*
 * Ties a ServerApp's message port to its client process.
 *
 * Haiku gave the port to the client team (set_port_owner), so the kernel
 * deleted it when the client died and ServerApp's read failed, which makes it
 * send AS_DELETE_APP and clean up. Renku ports live in the process that
 * created them (IPC_TRANSPORT.md: no cross-team set_port_owner), so app_server
 * watches the client with a pidfd and deletes the port itself when the client
 * exits. Same effect, Linux mechanism.
 */
#ifndef CLIENT_TEAM_WATCHER_H
#define CLIENT_TEAM_WATCHER_H

#include <OS.h>

namespace ClientTeamWatcher {

// Delete `port` when process `team` exits. B_BAD_TEAM_ID if it already has.
status_t Watch(team_id team, port_id port);

// Stop watching for `port` (the ServerApp is going away on its own).
void Forget(port_id port);

}  // namespace ClientTeamWatcher

#endif  // CLIENT_TEAM_WATCHER_H
