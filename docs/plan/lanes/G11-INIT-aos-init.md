# Grok 11: AOS Init as Renku's PID 1 (lane INIT)

Lane: `INIT`. Directory: `src/renku/init/`. Task IDs: INIT-001, INIT-002,
INIT-003, INIT-004, INIT-005, INIT-007, INIT-009, INIT-010, BUILD-005.
Read `COMMON.md` (worktree, landing and report rules apply), CLAUDE.md, and the
INIT rows in `docs/plan/MASTER_PLAN.md`.

AOS Init is AILang code: `~/Ailang-OS/Init.ailang` (1565 lines),
`ServiceDaemon.ailang` (456 lines), built with the AILang compiler in
`~/Ailang-Self-Hosting-` (see `~/Ailang-OS/BUILD.md`). It uses PostgreSQL for its
service table (INIT-009) and starts PostgreSQL itself.

## Work

1. **Fork** (INIT-001): copy `Init.ailang`, `ServiceDaemon.ailang` and what they
   import into `src/renku/init/`. Keep AOS's history note in the file header.
   Remove AOS-only steps that Renku doesn't have (AILang login screen, AOS
   framebuffer UI, AOS display server); Renku's display is app_server. Don't
   change `~/Ailang-OS`.
2. **Services** (INIT-003/004/005/009): service rows for Renku: `postgresql`,
   `registrar` (depends on postgresql only if it needs it; check), `app_server`,
   `input_server` (depends on app_server), with `depends_on`, `run_as` and
   `env_vars` enforced. Readiness: a service is ready when its well-known
   abstract socket (`\0renku/<uid>/service/<name>`, IPC_TRANSPORT section 4)
   accepts connections; init polls that (INIT-006 replaces polling later).
3. **Control socket and shutdown** (INIT-007 + approved decision): abstract
   Unix socket `\0renku/init/control`. Protocol, one line per request:
   `POWEROFF\n` or `REBOOT\n` → stop services in reverse dependency order, `sync`,
   `reboot(RB_POWER_OFF)` / `reboot(RB_AUTOBOOT)`; reply `OK\n` before acting or
   `ERR <text>\n`. Only root or the registrar's uid may send it (`SO_PEERCRED`).
   Lane SRV (G7) writes the client with exactly this protocol.
4. **Syscall numbers** (INIT-002): AOS Init makes raw syscalls; keep them
   x86-64 only (ARM64 deferred), and check every number against
   `src/linux-upstream/arch/x86/entry/syscalls/syscall_64.tbl`.
5. **Image** (BUILD-005, register row S-13): build the init binary on the host
   with the AILang compiler (static binary), add a buildroot step that installs it
   as `/sbin/init`, add `BR2_PACKAGE_POSTGRESQL` to
   `config/buildroot/configs/renku_qemu_x86_64_defconfig`, and switch
   `BR2_INIT_BUSYBOX` to `BR2_INIT_NONE`. Keep a kernel command-line escape hatch
   (`init=/bin/sh` must still work) and document it in `run-qemu.sh`'s header.
   Delete register row S-13 when BusyBox init is gone.

## Safety
Never run the init binary as PID 1 on the host. Test in the QEMU image
(`run-qemu.sh --headless`, SSH on port 2223) or in a PID namespace
(`unshare --user --map-root-user --pid --fork --mount-proc`).

## Acceptance
- The QEMU image boots with AOS Init as PID 1, starts PostgreSQL and the Renku
  services that exist (missing binaries reported, not crashing init),
  `POWEROFF` over the control socket shuts the guest down cleanly.
- Tests in a PID namespace: dependency ordering, `run_as`, `env_vars`, reverse-order
  shutdown, control-socket permission check.
