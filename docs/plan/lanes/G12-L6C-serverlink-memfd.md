# Grok 12: ServerLink over the socket transport, memfd shared memory (lane L6, phase C)

Lane: `L6`. Directories: `src/kanso/kits/app/` (LinkSender, LinkReceiver,
ServerMemoryAllocator, PortLink, ServerLink), `src/kanso/kits/interface/`
(BBitmap's area use), `src/kanso/servers/app_server/` (ClientMemoryAllocator,
ServerApp, ServerBitmap, BitmapManager), `src/kanso/libs/libkanso/port/` only if the
transport needs a receive-side fd API. Task IDs: IPC-008 (phase C).
Read `COMMON.md`, CLAUDE.md "No shoehorning", and **`docs/plan/IPC_TRANSPORT.md`
sections 3, 4 and phase C** before writing code.

Removes the last two L6 symbols in the link probe: `_kern_transfer_area`
(LinkSender.cpp:202) and `_kern_reserve_address_range`
(ServerMemoryAllocator.cpp:89). Don't implement either one. Delete the callers'
use of them and their declarations in `kanso/system/syscalls.h`.

## 1. Large ServerLink attachments: sealed memfd, not area transfer

`LinkSender::Attach` with data over the inline limit creates an area and transfers
it to the target team. Replace that branch:
- Copy the data into a `memfd_create(MFD_CLOEXEC|MFD_ALLOW_SEALING)`, seal it
  `F_SEAL_SHRINK|F_SEAL_GROW|F_SEAL_WRITE`, and queue the fd with the packet.
- `Flush` sends the buffer plus any queued fds in one message with
  `kanso::ipc::SendToPort(fTargetTeam, fPort, kLinkCode, ..., fds, n)`. It doesn't
  use `write_port`. A local target (same team) still works through the same call.
- `LinkReceiver` gets the fds with the packet, `mmap(PROT_READ, MAP_PRIVATE)`
  for the attachment, copies it out, then `munmap`s and `close`s it. The
  `area_id` read path (LinkReceiver.cpp ~289–320) is deleted.
- If the receive side of the transport can't hand fds to the reader today, add
  that to `libkanso/port`. The fds belong to the message: they're closed if
  the message is dropped, the port is deleted, or the reader is gone. Test for
  fd leaks (`/proc/self/fd` count before and after 1000 large sends).

## 2. app_server shared memory: memfds over the link

`ServerMemoryAllocator` (client) clones app_server's area by id and reserves
0x60000000 first so later clones land next to each other. On Kanso a foreign
`clone_area` is `B_BAD_VALUE` by design (IPC_TRANSPORT.md table).
- app_server's `ClientMemoryAllocator` backs each chunk with a memfd (not
  sealed: both sides write bitmaps) and sends the fd in the reply that
  announces the chunk today (AS_ACQUIRE/area-id messages). Keep the protocol
  message codes, and replace the area_id payload with the fd plus size.
- The client `mmap(MAP_SHARED)`s the fd and keeps it keyed by a server-chosen
  32-bit chunk id (not an area_id). `ServerMemoryAllocator::AddArea/RemoveArea`
  become `AddChunk/RemoveChunk`. Callers that need an `area_id` for
  `BBitmap::Area()` get a **local** area id: register the mapping with libkanso's
  area table if L4 exposes that (`create_area`-style import of an existing
  fd), otherwise return `B_ERROR` and list `Area()` in `API_DIFFERENCES.md`.
- Drop the address-range reservation. Nothing on Linux needs contiguous clones;
  the client never does pointer arithmetic across chunks (check that, and say
  in the report where you checked).
- Read-only server memory (`readOnly` true) is the same with `PROT_READ`.

## 3. Tests

Next to the code, GTest, run without app_server:
- LinkSender→LinkReceiver in one process and across a fork (reuse
  `l6_transport_helper` or add a mode): 10 B, 40 KB, 4 MB attachments,
  byte-for-byte equal, no fd leak.
- A stand-in "server" process that creates a chunk memfd and sends it; the
  client maps it, writes a pattern, and the server sees it (shared memory really
  is shared).
- Sender dies mid-message → receiver gets an error, not a hang. Use `ScaledMillis`
  for timeouts.

## Done when
- `scripts/link_probe.sh` shows L6 = 0 and the total down by 2. Run it with
  `--update-baseline` in the same commit.
- `shim_audit.sh` reports 0 unregistered findings; no `_kern_*area*` call is left
  in `src/kanso/kits` or `src/kanso/servers`.
- libkanso and kit tests pass; the 7-item report from COMMON.md.
