# Grok 10: Terminal on Linux ptys, plus cleanup (lane TERM)

Lane: `TERM`. Directories: `src/renku/apps/Terminal/`, plus the specific cleanup
files listed below. Read `COMMON.md` (including section 5b),
`docs/plan/SYSCALL_AUDIT.md`, `docs/plan/SHIM_REGISTER.md`.

## Part 1: Terminal

Upstream `src/haiku-upstream/src/apps/terminal/` (32 files, 16.6k lines).
Compile as `renku_terminal` per COMMON 5b.

- **ptys**: Haiku's Terminal opens BSD-style `/dev/pt/*` pairs (`Shell.cpp`).
  Port to Linux: `posix_openpt(O_RDWR | O_NOCTTY | O_CLOEXEC)`, `grantpt`,
  `unlockpt`, `ptsname_r`; child: `setsid`, open the slave as controlling
  terminal (`TIOCSCTTY`), `dup2` to 0/1/2, `execve` the user's shell from
  `getpwuid(getuid())->pw_shell`. Window size via `TIOCSWINSZ` on resize.
  `TERM=xterm-256color` and a terminfo entry that exists in the image.
- **`get_extended_team_info`** (title shows the foreground program and cwd): go
  through lane L2's implementation, or read `/proc/<pgrp-leader>/{cmdline,cwd}`
  for the pty's foreground process group (`tcgetpgrp` on the master).
- **`suspend_thread(fReaderThread)`** (`TermParse.cpp:231`): port to a
  cooperative pause (flag + futex/condition), not an emulation.
- `send_signal` (hangup/interrupt to the shell): `kill(-pgrp, sig)` for the
  process group.

## Part 2: cleanup items nobody owns

- **Packed-member undefined behavior** (STUB_AUDIT "Known warnings"):
  `kits/app/Message.cpp` lines ~788–817 and `MessageAdapter.cpp` ~577–582 take
  addresses of packed `message_header`/`field_header` members. Replace with
  `memcpy` into locals or unaligned accessors. Build with `-Waddress-of-packed-member`
  clean, run all tests. Tick the item off.
- **Platform guards, "audit pass (unassigned)"** in `SHIM_REGISTER.md`:
  `kits/support/BlockCache.cpp`, `String.cpp`, `Url.cpp`,
  `kits/translation/TranslationUtils.cpp`, `kits/shared/Keymap.cpp`,
  `libs/include/renku/shared/EntryFilter.h`, `libs/icon/IconUtils.cpp`. For each
  guard: read both branches, keep the one right for Renku (no `__HAIKU__`),
  delete the guard, and write the decision in the commit message. Remove those
  rows from the register.

## Acceptance
- `renku_terminal` builds; probe symbols owned; shim audit clean, with the
  cleanup rows removed from the register.
- Tests: open a pty pair, run `/bin/echo hello` through the Shell code, read
  `hello` back; window-size ioctl round trip; the cooperative pause; foreground
  process name and cwd lookup for a child shell.
