// Process-local ports and, later, the cross-process send path.
// Design: docs/plan/IPC_TRANSPORT.md.
#ifndef RENKU_PORT_PORT_H
#define RENKU_PORT_PORT_H

#include <OS.h>

#include <cstddef>
#include <cstdint>

namespace renku {
namespace ipc {

// Level-triggered epoll fd, readable while at least one message is queued.
// Owned by the port. Valid until delete_port drops the last reference.
// Do not close it. Returns -1 if the id is unknown.
int PortEpollFd(port_id id);

}  // namespace ipc
}  // namespace renku

#endif  // RENKU_PORT_PORT_H
