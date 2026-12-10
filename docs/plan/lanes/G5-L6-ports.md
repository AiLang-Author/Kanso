# Grok 5: L6 ports, phase A (process-local), then phase B (cross-process)

Lane: `L6`. Directory: `libkanso/port/`. Task IDs: IPC-001, IPC-002, IPC-003,
IPC-005. Read `COMMON.md` first, then **`docs/plan/IPC_TRANSPORT.md`**: it's the
design, and this file only adds the work order. Don't deviate from it; if
something in it is wrong or unclear, stop and report instead of improvising.

Upstream semantics: `src/system/kernel/port.cpp` (blocking, capacity, close vs
delete, error codes), userland `src/system/libroot/os/port.c`.

## Phase A: process-local ports (start now)

Design section 1. `IdTable<Port>`, IDs starting at a random offset per process.

- `create_port(capacity, name)`, `delete_port`, `close_port`,
  `write_port(_etc)`, `read_port(_etc)`, `port_count`, `port_buffer_size(_etc)`,
  `_get_port_info`, `_get_next_port_info`, `_get_port_message_info_etc`,
  `set_port_owner` (same team → B_OK, other team → `B_NOT_SUPPORTED`, per design
  section 6).
- Exact Kanso semantics from kernel `port.cpp`: capacity blocks writers;
  `B_RELATIVE_TIMEOUT` with 0 → `B_WOULD_BLOCK`; expired → `B_TIMED_OUT`;
  `B_CAN_INTERRUPT`; `close_port` lets readers drain and then fail, while writers
  fail at once; `delete_port` wakes all blocked readers/writers with
  `B_BAD_PORT_ID`; zero-length messages (BLooper's doorbell) work; buffer too
  small for `read_port` → as upstream (truncate or error; check).
- Deadlines from `core/Timeout.h`. Each port exposes an epoll fd that's readable
  when a message is queued (design section 1), so `wait_for_objects` can use it
  later. Writers blocked on capacity wait on a futex/condvar, not on epoll.
- Unknown or foreign port IDs → `B_BAD_PORT_ID`, never success.

Tests: FIFO order; capacity blocking + timeout; close vs delete with blocked
readers and writers; zero-length messages; `port_buffer_size_etc` on an empty
port with a timeout; 8 writers × 1 reader stress with message integrity checks.

**Phase A milestone (IPC-001):** once lanes L1–L3 have landed on main (check
the probe: L1, L2, L3 at 0), add `port/tests/LooperTest.cpp`: a test that links
`kanso_app` + `kanso_support` + libkanso (and what the linker then demands), runs
a `BLooper` in this one process, posts messages from several threads, gets them
handled in order, uses `BMessenger::SendMessage` with a synchronous reply
between two loopers, and quits cleanly. That's the first real Kanso messaging on
Linux. If kit linking still fails on other lanes' symbols, land the test
disabled with the exact missing list.

## Phase B: cross-process transport (after phase A lands)

Design sections 2, 3, 4 (discovery only, not ServerLink), 7.

- Abstract `SOCK_SEQPACKET` listener per port at `\0kanso/<uid>/<pid>/<port_id>`,
  feeding the same queue; `SO_PASSCRED` + `SCM_CREDENTIALS` for the sender's
  team; reject other uids.
- `kanso::ipc::SendToPort(team, port, code, data, size, flags, timeout, fds)`
  in a Kanso header under `port/`. Wire it into `BMessage::_SendMessage`'s remote
  branch and the reply path (`kits/app/Message.cpp`), and `KMessage::SendTo` (gets
  a team parameter). Those are the only kit edits. Connection cache per design
  open question 1 (LRU, 64).
- Large messages: replace `_FlattenToArea` + `_kern_transfer_area` with a sealed
  memfd sent via `SCM_RIGHTS` (design section 3). On the receiving side,
  `BMessage` unflattens from the mapped memfd. `_kern_transfer_area` disappears.
- `BMessenger::operator==` / `operator<` compare `fTeam` too (design section 7).
- Service discovery: `kanso_publish_port(port, name)`, `find_port(name)` for
  published names, `get_launch_daemon_port()`; everything else
  `B_NAME_NOT_FOUND` (design sections 4 and 6).
- `_kern_reserve_address_range`, `_kern_register/unregister_messaging_service`:
  remove their callers per design section 6 where they only served the
  replaced paths. Otherwise leave them and explain.

Tests (two processes via `fork`, the child exec'ing a small helper test binary
so it's a clean process): BMessage round trip with synchronous reply both
ways; a > 40 KB message via memfd; sending to a dead team → `B_BAD_PORT_ID`;
another uid rejected (skip if not root-capable; say so); `find_port` on a
published service name.

## Not in this lane
ServerLink over sockets (phase C, lands with app_server), the media kit.


## Shims you own (docs/plan/SHIM_REGISTER.md)
- **S-11** (with L5): delete the port/area `_kern_*` declarations from
  `system/syscalls.h` as their callers move to `SendToPort`/memfd.
- Platform guards in `kits/app/RegistrarDefs.cpp` and `kits/interface/Window.cpp`
  (messaging paths): keep one path each.

## Acceptance
- Probe: L6 = 0, except what phase C owns (`_kern_reserve_address_range` if
  still referenced by ServerMemoryAllocator), explained.
- Phase A and B tests green; LooperTest enabled once L1–L3 are in.
