# Grok 7: registrar and input_server (lane SRV)

Lane: `SRV`. Directories: `src/renku/servers/registrar/`,
`src/renku/servers/input_server/`. Task IDs: IPC-007 (registrar protocol),
IPC-011 (input path), GFX-002 (evdev into input_server).
Read `COMMON.md` (including section 5b), `docs/plan/SYSCALL_AUDIT.md`
(sections 3 and 4) and `docs/plan/IPC_TRANSPORT.md`.

Upstream: `src/haiku-upstream/src/servers/registrar/` (30 files, 12.5k lines),
`src/servers/input/` (11 files), `src/add-ons/input_server/devices/{keyboard,mouse}/`.

## Registrar

Compile as `renku_registrar` (static) per COMMON 5b. Decisions that shape it
(SYSCALL_AUDIT section 4, approved):

- **Authentication server is dropped.** Don't copy `AuthenticationManager.*`.
  Delete the code that starts it, the `parse_passwd_line`/`parse_group_line`/
  `parse_shadow_pwd_line` users and `set_registrar_authentication_port`. Haiku
  clients asking the registrar for user info get `B_NOT_SUPPORTED`. Anything in
  the kits that called it uses glibc (`getpwuid`/`getgrouplist`) instead. List the
  call sites you changed.
- **Shutdown**: `ShutdownProcess` keeps Haiku's app-quitting order and UI.
  The final step (`_kern_shutdown`) becomes a request to AOS Init on its control
  socket: abstract Unix socket `\0renku/init/control`, one line
  `POWEROFF\n` or `REBOOT\n`, reply `OK\n` or `ERR <text>\n`. Put the client in
  one small function; if the socket isn't there, return an error to the shutdown
  UI (never pretend it worked). The INIT lane (G11) implements the server side
  with exactly this protocol.
- **Delete with callers**: `_kern_kernel_debugger`,
  `_kern_register_messaging_service`/`_kern_unregister_messaging_service` (the
  Haiku kernel → registrar event channel). For each event the registrar got
  that way, find the Linux source (inotify, rtnetlink, pidfd for team exit)
  or drop it with a note in your report.
- Team tracking (`TRoster` app list): team = PID. Watch app exit with a
  pidfd per registered app in the registrar's event loop, instead of Haiku's
  kernel notifications.
- MIME database, clipboard, roster messaging: keep; they use BMessage/BMessenger,
  which lane L6 provides. The registrar publishes its port as the
  `registrar` service (`renku_publish_port`, IPC_TRANSPORT section 4).

## input_server

Compile as `renku_input_server`. Device add-ons: Haiku's keyboard and mouse
add-ons read Haiku kernel input drivers. **Replace them with one evdev device
add-on** built on `renku_hw`'s `InputManager` (`src/renku/libs/hw/`), which
already does device discovery, inotify hotplug, classification and evdev →
Haiku key codes. The add-on is a `BInputServerDevice` that turns `InputEvent`s
into Haiku `B_KEY_DOWN`/`B_KEY_UP`/`B_MOUSE_MOVED`/`B_MOUSE_DOWN`/`B_MOUSE_UP`/
`B_MOUSE_WHEEL_CHANGED` messages with the fields input_server expects (modifiers,
raw char, bytes, clicks, buttons). Keymap handling stays Haiku's (`Keymap` code
from libshared).

Link to app_server (`IPC-011`): Haiku passes events through a shared-memory
ring and a semaphore/port. Use IPC_TRANSPORT's model: a `SOCK_SEQPACKET`
connection to the app_server service carrying event batches. Implement the
input_server side; the app_server lane (G9) implements the receiving side. Agree on
the message layout by writing it down first in `docs/plan/INPUT_PROTOCOL.md`;
G9 reads it.

## Acceptance
- `renku_registrar` and `renku_input_server` build; the probe shows their new
  symbols all owned (COMMON 5b); `scripts/shim_audit.sh` clean.
- Tests: evdev add-on translation with a fake `InputManager` source (key with
  modifiers, mouse move/buttons/wheel); shutdown client against a fake init socket
  (OK and ERR paths, socket missing → error); registrar team tracking with a
  forked child exiting.
- Report includes every Haiku kernel event the registrar used to get and what
  replaced it.
