# Grok 39: rename Renku to Kanso everywhere (lane RENAME)

Lane: `RENAME`. Task IDs: NAME-001 and up.
Work in `~/kanso-wt/RENAME` on branch `lane/RENAME`, from current
`origin/main`. Read `COMMON.md`, `CLAUDE.md` (its first section already says
what keeps the Haiku name). Commit to `lane/RENAME` only; push nothing.
The real PC is off limits (COMMON.md 4b).

## Why phases

The project and its repositories are now Kanso OS (GitHub
`AiLang-Author/Kanso`, `Kanso-Ports`). The old name is in 4,753 file paths
(mostly `src/renku/...`), about 5,600 lines (`RENKU_*` 1,102, `renku-*`
program and script names 711, `librenku` 284, `/usr/lib/renku` and
`/usr/share/renku` 221, `/etc/renku` 44, `.config/renku` 8, `@renku/...`
socket names, `x-vnd.Renku-*` signatures), and in host directories
(`~/RenkuLin`, `~/renku-wt`, `~/renku-br`, ...). Many lanes are open on
branches (`vfs`, `lane/AUDIO`, `lane/BROWSER`, `lane/GL`, `lane/PORTS`,
`lane/SELFHOST`, ...). Moving 4,753 paths at once would make every one of
them conflict on nearly every file. So: names that users and the running
system see first, internal paths last, at a moment the user picks.

## What does NOT change

- Anything CLAUDE.md says keeps the Haiku name: `application/x-vnd.Haiku-*`
  signatures, `__HAIKU__`, `libbe`, the `user.haiku.` attribute prefix,
  Haiku, Inc. copyright lines.
- `src/haiku-upstream`, `src/linux-upstream`.
- The AILang Init (it is "AOS Init"; only its Renku-specific strings and
  paths follow the phases below).

## Phase 1 — what people see (one commit, any time)

- Docs, READMEs, lane docs, comments that describe the product: "Renku" →
  "Kanso". Historical lane reports and commit messages stay as they are.
- User-visible strings in apps, preferences, About, Deskbar, installer
  text, boot messages.
- No path, binary, variable or socket name changes in this phase.

## Phase 2 — runtime names, with migration (one lane, tested on QEMU)

Change these together, because the running system must agree with itself,
and give each one a migration so an installed machine keeps working:

| Old | New | Migration |
|---|---|---|
| `~/.config/renku` (`B_USER_SETTINGS_DIRECTORY`) | `~/.config/kanso` | at first start, move the old directory if the new one is absent; leave a symlink for one release |
| `/etc/renku`, `/usr/lib/renku`, `/usr/share/renku` | `/etc/kanso`, `/usr/lib/kanso`, `/usr/share/kanso` | image layout (`renku-stage.sh`); `/etc/resolv.conf` link target and every path in Init's `Schema.ailang` service rows |
| `@renku/...` abstract sockets | `@kanso/...` | all programs ship together; no compat needed, but grep both trees for the literal |
| `renku-svc`, `renku-init`, `renku-*` helpers | `kanso-svc`, ... | Init's service table rows; update existing rows on upgrade (`ON CONFLICT ... DO UPDATE` on `binary_path`) |
| `application/x-vnd.Renku-*` signatures | `application/x-vnd.Kanso-*` | the MIME db is rebuilt at boot; check stored settings that hold a signature (Deskbar, Tracker) |
| `RENKU_*` environment variables read at runtime | `KANSO_*` | read both for one release, warn on the old one |
| `RENKU.TAG` on the boot partition, GPT/MBR ids `52454e4b...` ("RENK") | `KANSO.TAG`; keep the old partition ids | the hidden GRUB config searches for the tag: search for either, so installed PCs still boot. Do not change partition UUIDs on installed disks |

Test on a QEMU guest built from the old image and upgraded with the new
files: settings, Deskbar items, Iceweasel profile and the MIME db survive;
a fresh image works too. Real-PC commands go in the report.

## Phase 3 — build system and scripts (one commit)

`scripts/renku-*.sh` → `scripts/kanso-*.sh` (keep the old names as
one-line wrappers that print a note and exec the new one, for one release,
because lanes and docs call them), CMake option and variable names
(`RENKU_BUILD_*` → `KANSO_BUILD_*`, accept the old ones with a deprecation
message), buildroot package and defconfig names (`renku` → `kanso`,
`renku_qemu_x86_64_defconfig` → `kanso_x86_64_defconfig`,
`BR2_PACKAGE_RENKU_*` → `BR2_PACKAGE_KANSO_*`, `RENKU_OVERRIDE_SRCDIR`),
host default directories in scripts (`~/renku-br` → `~/kanso-br`, read the
old one if it exists).

## Phase 4 — source paths (only when the user says the lanes are merged)

`src/renku/` → `src/kanso/`, `librenku` → `libkanso`, include paths
(`<renku/...>` → `<kanso/...>`), the `renku::` namespace, `RENKU_` macros in
headers. Do this with `git mv` in one commit so history follows, run on a
day with no open lane branches (ask the user; list the open branches and
how far each is behind main before starting). Rebase guidance for any lane
still open goes in the report.

## Host directories (the user's machine, not a git change)

Write a script, do not run it: `scripts/kanso-host-rename.sh` that, with
every Kanso process stopped, moves `~/RenkuLin` → `~/Kanso`,
`~/renku-wt` → `~/kanso-wt`, `~/renku-br` → `~/kanso-br`, fixes the
worktree links (`git worktree repair`), the buildroot out-tree paths
(`BR2_EXTERNAL` in `.config`, `local.mk`), and the submodule urls, and
prints what it changed. Dry-run mode by default. The user runs it.

## Checks for every phase

- `cmake` configure + build + `ctest`; `link_probe.sh` 0;
  `shim_audit.sh` 0 unregistered.
- `git grep -i renku` count before and after, and the list of what is
  left on purpose (compat reads, wrappers, history).
- The QEMU image boots to the desktop with the tray applets, sound, network.

## Done when

Phases 1-3 landed on `lane/RENAME` (reviewed, then merged by Claude or the
user), phase 4 planned with the user's date, the host script written and
dry-run output in the report, and the 7-item report.
