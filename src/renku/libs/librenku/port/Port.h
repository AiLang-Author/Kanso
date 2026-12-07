// Process-local ports and the cross-process send path.
// Design: docs/plan/IPC_TRANSPORT.md sections 1–4 and 7.
#ifndef RENKU_PORT_PORT_H
#define RENKU_PORT_PORT_H

#include <OS.h>

#include <cstddef>
#include <cstdint>

namespace renku {
namespace ipc {

// Level-triggered epoll fd, readable while at least one message is queued
// or a remote client is waiting to be read. Owned by the port. Valid until
// delete_port drops the last reference. Do not close it. Returns -1 if the
// id is unknown or is only a discovery proxy.
int PortEpollFd(port_id id);

// OR into SendToPort's flags. Not a Haiku timeout flag. The message body is
// the single sealed memfd in `fds`; `data`/`size` are ignored.
constexpr uint32 kSendMemfdPayload = 0x40000000u;

// team == this process (or < 0) writes the local queue. Otherwise one
// SEQPACKET to \0renku/<owner-uid>/<team>/<port>, cached LRU 64.
// ECONNREFUSED / ENOENT / a dead team → B_BAD_PORT_ID.
// fds may be null when fdCount is 0. The caller keeps ownership of fds.
status_t SendToPort(team_id team, port_id port, int32 code, const void* data,
	size_t size, uint32 flags, bigtime_t timeout, const int* fds,
	size_t fdCount);

// Cached connect probe for BMessenger::IsValid on a remote (team, port).
bool ProbePort(team_id team, port_id port);

}  // namespace ipc
}  // namespace renku

// Binds \0renku/<uid>/service/<name> so it feeds `port`. find_port connects
// there, reads the port id, and (for another team) installs a local proxy
// whose get_port_info.team is the server pid from SO_PEERCRED.
extern "C" status_t renku_publish_port(port_id port, const char* name);

#endif  // RENKU_PORT_PORT_H
