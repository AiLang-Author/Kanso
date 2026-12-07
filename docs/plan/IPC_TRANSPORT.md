# IPC Transport: ports, messaging and cross-process memory

Status: design, 2026-12-06. Owner of the decisions: Claude (review), user (approval).
Implemented by lane L6 (`src/renku/libs/librenku/port/`). Read CLAUDE.md first.

## The rule

The transport is centralized beneath `BMessenger`/`BMessage` and beneath
`ServerLink` (`LinkSender`/`LinkReceiver`). Individual messaging consumers are
**not** rewritten one by one. There is **no global, cross-process port
namespace**: no Haiku kernel emulation. A `port_id` is a process-local handle;
it is only meaningful across processes together with its owning team, as the
`(team, port)` pair that `BMessenger` already carries.

## What the code does today (facts this design rests on)

- `BMessenger` stores `(fTeam, fPort, fHandlerToken)`; `IsTargetLocal()` is
  `current_team() == fTeam` (`kits/app/Messenger.cpp:90`).
- `BMessage::_SendMessage(port, portOwner, token, ...)` (`kits/app/Message.cpp:2165`):
  - **local target**: the message is copied straight into the target looper's
    `BMessageQueue` via `BDirectMessageTarget`. The port is used only as a
    **doorbell**: a 0-byte `write_port_etc` when the queue was empty.
  - **remote target**: the message is flattened and sent with
    `write_port_etc(port, kPortMessageCode, buffer, size)`.
  - **large remote message** (> 10 pages): flattened into an area, which is
    handed to the receiver with `_kern_transfer_area`.
  - It knows the target team (`portOwner`) at the moment of sending.
- `BLooper` reads its port with `port_buffer_size_etc` + `read_port_etc` and
  checks `port_count` (`kits/app/Looper.cpp:380,1093,1110,1165`).
- Synchronous sends use per-thread cached reply ports (`Message.cpp:2094`ff).
  Replies go back through the same `_SendMessage` with `reply_team/reply_port`
  from the message header, so they are team-aware too.
- Discovery: `find_port(SERVER_PORT_NAME)` (app_server, `AppMisc.cpp:252`),
  `find_port(B_REGISTRAR_PORT_NAME)` (`Roster.cpp:2706`),
  `find_port(B_LAUNCH_DAEMON_PORT_NAME)` / `get_launch_daemon_port()`
  (`LaunchRoster.cpp:359`).
- Port users outside the media kit: AppMisc, LinkReceiver, LinkSender, Looper,
  Message, Window. Area users: Link*, Message (large messages),
  ServerMemoryAllocator, Bitmap. The media kit is the other large user (later).

## Design

### 1. A port is a process-local object

`create_port` creates a `Port` in an `IdTable<Port>` (`core/IdTable.h`):

- an in-memory queue of messages `{code, bytes, attached fds, sender team}`,
  bounded by the Haiku `capacity` (writers block, honoring timeouts);
- one `epoll` fd that becomes readable when the port has a message. It watches
  an `eventfd` doorbell for local writes plus the port's listening socket and
  accepted connections (section 2). Because that epoll fd is itself pollable,
  `wait_for_objects(B_OBJECT_TYPE_PORT)` can be built on it later.

Process-local API semantics (exact Haiku behavior, tested):
`create_port`, `delete_port`, `close_port` (reads drain, then `B_BAD_PORT_ID`;
writes fail at once), `read_port(_etc)`, `write_port(_etc)` with
`B_RELATIVE_TIMEOUT`/`B_ABSOLUTE_TIMEOUT`/`B_CAN_INTERRUPT`, `port_count`,
`port_buffer_size(_etc)` (size of the next message), `_get_port_info` and
`_get_next_port_info` for this process's ports.

The `BDirectMessageTarget` local path stays exactly as it is. Its 0-byte
doorbell write becomes an eventfd write. In-process messaging needs no sockets.

Port IDs start at a random offset per process (`getrandom`), so a stale
`(team, port)` left over after PID reuse is unlikely to hit a live port.

### 2. Cross-process: the `(team, port)` address

Every port gets a listening `SOCK_SEQPACKET` Unix socket in the **abstract
namespace** at `\0renku/<uid>/<pid>/<port_id>`. SEQPACKET keeps message
boundaries, which is exactly the port model. Abstract names need no filesystem
cleanup: the kernel drops them when the process exits.

Send (`renku::ipc::SendToPort(team, port, code, data, size, timeout, fds)`):
- `team == current team` → local queue.
- otherwise → connect (cached per `(team, port)`) to the abstract name, then
  `sendmsg` one packet: `{int32 code; uint32 flags;} + payload`, with fds as
  `SCM_RIGHTS`. Timeouts use `poll(POLLOUT)`. `ECONNREFUSED`/`ENOENT` →
  `B_BAD_PORT_ID`.
- the receiver gets the sender's pid/uid from `SO_PASSCRED`/`SCM_CREDENTIALS`
  (feeds `port_message_info.sender_team`), and rejects other uids.

`write_port(port_id)` has no team argument, so the public `write_port`/
`write_port_etc` only address **this process's** ports. An unknown ID returns
`B_BAD_PORT_ID`, never silent success. Cross-process sends go through
`SendToPort` and are wired in at exactly these places:
- `BMessage::_SendMessage` remote branch (passes `portOwner`);
- reply sending (same function, `reply_team`);
- `KMessage::SendTo` (gets a team argument);
- `ServerLink` (section 4).

### 3. Large messages: memfd instead of area transfer

The `_FlattenToArea` + `_kern_transfer_area` branch becomes: flatten into a
`memfd`, seal it (`F_SEAL_SHRINK|F_SEAL_GROW|F_SEAL_WRITE`), and send it as
`SCM_RIGHTS` with a small header packet. The receiver maps it read-only and
unflattens. `_kern_transfer_area` disappears from the kits.

### 4. ServerLink and service discovery

- **Discovery** uses well-known abstract names, not a port registry:
  `\0renku/<uid>/service/<name>` (`app_server`, `registrar`, `launch_daemon`).
  A server publishes a port under a service name with
  `renku_publish_port(port_id, name)`, which binds an extra listening socket
  that feeds the same port. `find_port(name)` connects to the service name and
  returns a local proxy port_id plus the server's team (from `SO_PEERCRED`) for
  published names. For any other name it returns `B_NAME_NOT_FOUND`.
  `get_launch_daemon_port()` uses the same path.
- **ServerLink** (`LinkSender`/`LinkReceiver`, the app_server protocol) moves to
  one connected SEQPACKET socket per client, created when the client connects
  to the app_server service. `LinkSender::Flush` sends a packet;
  `LinkReceiver` receives. Shared memory from app_server
  (`ServerMemoryAllocator`, `BBitmap`) arrives as memfds over the same socket.
  This is phase C and lands with IPC-006 / GFX-003 / GFX-010, when app_server
  itself is ported.

### 5. Areas

Process-local areas are lane L4 (`memfd_create` + `mmap`, in an
`IdTable<Area>`): `create_area`, `delete_area`, `area_for`, `find_area`,
`set_area_protection`, `resize_area`, `_get_area_info`. Each area keeps its
memfd. Cross-process sharing **never** goes by area_id. A memfd travels over a
socket, and the receiver calls `renku_area_import(fd, ...)` to get a local
area_id. `clone_area(id)` works for this process's areas and returns
`B_BAD_VALUE` for others.

### 6. Explicitly not supported (returns an error, never fake success)

| Call | Result | Why |
|---|---|---|
| `write_port`/`read_port` on another process's port_id | `B_BAD_PORT_ID` | IDs are process-local; use `SendToPort` |
| `find_port` for unpublished names | `B_NAME_NOT_FOUND` | no global namespace |
| `_get_port_info`/`port_count` for remote ports | `B_BAD_PORT_ID` | no global namespace |
| `set_port_owner(port, other_team)` | `B_NOT_SUPPORTED` (same team: `B_OK`) | ports die with their process |

`BRoster::Launch` does not create the new app's looper port. The app creates
that port in its own process and sends it with `CompleteRegistration`. The
registrar used to create the port and call `set_port_owner` to hand it over;
that call returns `B_NOT_SUPPORTED`, so launch never resumed the image.

Launch messages (`B_ARGV_RECEIVED`, `B_REFS_RECEIVED`, `B_READY_TO_RUN`, and
any caller-supplied messages) can be ready before the app has a port. The
registrar holds them on the pre-registered team and writes them, in the order
they were queued, once `CompleteRegistration` stores the port. A launch whose
port is already known is sent immediately, so a message is not sent twice.
`launchSuspended` returns after the messages are accepted and before the app
runs. Waiting for registration there would deadlock: the caller has to resume
the thread before the app can register. There is no sleep. If the process
exits first, `TeamWatch` drops the held messages, removes the pre-registered
entry, and fails a waiting `IsAppRegistered` request.
| `clone_area` of a foreign area_id | `B_BAD_VALUE` | memfd over a socket instead |
| `_kern_register_messaging_service` | removed with its caller | Haiku kernel messaging |

### 7. BMessenger fixes that come with this

- `BMessenger::operator==` and `operator<` must compare `fTeam` too. port_ids
  are only unique per process, so two messengers to different processes can
  share a port_id.
- `BMessenger::IsValid()` for remote targets is a connect probe (cached), not
  `get_port_info`.

## Phases for lane L6

- **A (now):** process-local ports (section 1) with full Haiku semantics and
  unit tests. Then, once L1–L3 have landed, a BLooper test in a single
  process: an app links `renku_app` + `renku_support` + librenku, runs a
  BLooper, posts and handles messages, and quits. That's IPC-001's first
  milestone.
- **B:** cross-process `(team, port)` transport (sections 2, 3, 7), service
  names, `find_port`, `get_launch_daemon_port`. Test: two processes exchange
  BMessages, synchronous replies included, plus a > 40 KB message via memfd.
- **C (with app_server):** ServerLink over sockets, memfd shared memory for
  app_server. Not part of the current lane.

The media kit (PortPool, DataExchange, buffers) uses the same `SendToPort` +
memfd pieces later (IPC-009). Don't special-case it now.

## Open questions (decide before phase B)

1. Connection caching limit and eviction for `(team, port)` sockets. Proposed:
   LRU with 64 entries per process.
2. Whether `wait_for_objects` needs semaphores. A futex isn't pollable; if a
   real caller needs it, a sem gets an optional eventfd. Check callers first.
