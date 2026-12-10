# Grok 14: link the servers and run them under AOS Init (lane LINK)

**Start only after the link probe reports 0** (G12 + G13 landed). Lane: `LINK`.
Directories: top-level and per-target `CMakeLists.txt`, `config/buildroot/package/kanso/`,
`src/kanso/init/` (service rows only). Task IDs: BUILD-006, INIT-011.
Read `COMMON.md`, CLAUDE.md, and the INIT lane report in `docs/plan/lanes/G11-INIT-aos-init.md`.

The probe at 0 means the archives have no missing symbols. Now make real programs
and boot with them. Today the image's kanso-svc prints `missing net_server`,
`missing registrar`, `missing app_server` because the binaries don't exist.

## 1. Shared libraries, then programs
- Build the kits as shared libraries an app links against, in the sonames apps
  expect: `libbe.so` (app, interface, storage, support, locale as upstream
  groups them), plus `libnetwork`/`libbnetapi`, `libtracker`, `libtranslation`.
  Use upstream's Jamfile grouping (in git history, or the
  `src/haiku-upstream/src/kits/Jamfile`) as the reference, link with `-z defs`,
  and use the version script `link_probe.sh` generates. Statics stay for tests.
- Turn `KANSO_LINK_PROGRAMS` ON by default. Define the option **once**, in the
  top-level file, and remove the duplicate `option()` lines in registrar and
  app_server's CMakeLists.
- Every server and app target must link: app_server, registrar, input_server,
  net_server, Tracker, Deskbar, Terminal. A link failure is a bug to fix in the
  owning code, not something to stub; anything you can't fix goes in the report
  with the symbol and the owning lane.

## 2. Into the image
- `kanso.mk` installs the shared libs to `/usr/lib` and the servers/apps to the
  paths in `src/kanso/init/Schema.ailang` (`/usr/bin/<name>`); keep them in step.
- Init (`Init.ailang` `Init_Bringup`) runs `udhcpc`, and net_server runs its own
  DHCP client with `KANSO_NET_SERVER_CONFIGURE=1`. Two DHCP clients on eth0
  fight, so skip `udhcpc` when `/usr/bin/net_server` exists. dropbear and
  getty stay.
- Rebuild: `scripts/kanso-buildroot.sh`. Boot with
  `config/buildroot/board/kanso/qemu-x86_64/run-qemu.sh --headless` and SSH on port 2223.

## 3. Acceptance, in the QEMU guest (never on the host desktop)
- `kanso-svc` shows net_server, registrar, app_server, input_server running, and
  their PIDs stay the same for 60 s (no restart loop). Paste the svc status
  output and the serial log from boot to steady state.
- app_server holds `/dev/fb0` and the VT is in `KD_GRAPHICS`. A screenshot via
  QEMU's monitor `screendump` is enough; a solid desktop color is a pass.
- eth0 has a DHCP address from net_server (`ip addr`), and SSH still works.
- `poweroff` via the Init control socket still shuts down cleanly.
- If a server crashes, get a backtrace (gdbserver is in the image, or add it)
  and report it with the lane that owns the code. Don't paper over it.

## Report
The 7 items from COMMON.md, plus: the sizes of the shared libs, the boot time to all
servers running (under KVM), and every symbol or crash handed to another lane.
