# Grok 34: KansoPorts, hpkg packages, static apps, and the AOS VFS (lane PORTS)

Lane: `PORTS`. Starts as a **design study** (like G26), then a first batch.
Directories: new `docs/plan/PORTS_DESIGN.md`, new `src/kanso/tools/ports/` (the
recipe converter and builder), the package kit and `package` tool under
`src/kanso/kits/package/` and `src/kanso/bin/package/`, the install-location and
capability parts of `src/kanso/init/` (new files where possible), their tests and
`docs/plan/API_DIFFERENCES.md`. The ports tree itself is the separate
Kanso-Ports repository (below).
Task IDs: PKG-001 and up.
Work in `~/kanso-wt/PORTS` on branch `lane/PORTS`, from current main.
Read `COMMON.md`, CLAUDE.md, and the AOS documents named below. Commit to
`lane/PORTS` only; push nothing.

## The user's decisions (binding)

1. **Fork HaikuPorts** and batch-fix its recipes for Kanso: keep the Kanso GUI
   code, remove the workarounds that exist only because Kanso has libroot instead
   of glibc and no Linux kernel.
2. **Keep hpkg.** Kanso's package format stays the package format.
3. **Apps are statically compiled.**
4. **Use the AOS VFS design** to manage software installs and install
   locations, permissions and capabilities, and app sandboxing.

## Part A: design study (`docs/plan/PORTS_DESIGN.md`)

Answer each question with the options, what each costs, and a recommendation.
Measure where you can. Then stop and report for the user to pick, as G26 did.

### 1. Which recipes matter

HaikuPorts has thousands of recipes. Most exist to make Linux/Unix software
build on Kanso (libraries, CLI tools, autotools patches). On Kanso those are
pointless: buildroot already builds the real Linux versions against glibc.
- Classify every recipe (script it; don't do it by hand): **Kanso-native** (uses
  `libbe` or the kits: GUI apps, Kanso frontends, Kanso backends like Gecko's
  `widget/kanso` or Qt's Kanso platform plugin), **portable with a Kanso patch
  set** (the patches are only POSIX workarounds), or **Linux software buildroot
  already has**.
- Only the first group, plus anything buildroot lacks, becomes a KansoPorts
  recipe. Give the counts and the top 50 by user value.

### 2. The fork and the converter

- Fork: **https://github.com/AiLang-Author/Kanso-Ports**, a full-history clone of
  HaikuPorts (`master`), checked out at `~/Kanso-Ports`. Remotes: `origin` is
  Kanso-Ports, `upstream` is haikuports/haikuports with pushes disabled. Pull
  upstream fixes with `git fetch upstream && git merge upstream/master`. Work
  there on `master` in small commits; no extra branches on GitHub.
- A converter in `src/kanso/tools/ports/` that rewrites a recipe for Kanso:
  drop `$portPackageLinksDir`/`haiku_devel` assumptions, map `REQUIRES`/
  `BUILD_REQUIRES` names to buildroot packages or KansoPorts packages, strip
  patches that only paper over libroot (classify each patch hunk: Kanso GUI vs
  POSIX workaround). Batch mode with a report of what it could not decide.
- How recipes build: KansoPorter (`kansoporter`, Python) runs on Kanso today.
  Port it to run on Linux against the Kanso sysroot, or write a small Kanso
  driver that reads the same recipe format. Decide.

### 3. hpkg on Linux

Kanso's hpkg is a compressed, attribute-carrying archive that packagefs mounts
read-only and unions per install location.
- Port Kanso's package kit (`src/haiku-upstream/src/kits/package`) and the
  `package` CLI so Kanso can create, list and extract `.hpkg` files. These are
  userland and largely portable.
- **Activation without packagefs** (a Kanso kernel filesystem): options are a
  FUSE packagefs, extracting into a VFS-managed location with a database row per
  file, squashfs/erofs images converted from hpkg, or overlayfs layers. Weigh
  attributes (xattrs), atomic install/remove, rollback, boot speed and
  complexity. This choice and part 5 are one decision.
- Repositories and `pkgman`: say what it takes to keep Kanso's repo format
  (`repo` files, checksums, signatures).

### 4. Static apps

The user wants apps statically compiled. CLAUDE.md lists "standard dynamic
linker" as fixed; the user's decision updates it for **apps**. Work out the
real boundaries and recommend:
- What "static" covers: the Kanso kits (`libbe`, interface, tracker, media ...)
  and libstdc++ linked into each app, with glibc still dynamic (glibc static
  breaks NSS, `dlopen` and `iconv`), or fully static. Measure app sizes both ways
  for three apps (StyledEdit, Tracker, MediaPlayer) and the image-size effect.
- Things that must stay dynamic or need a design: add-ons loaded with `dlopen`
  (translators, media plugins, input/screen-saver add-ons, Deskbar replicants,
  G22's app modules), and the servers (app_server, registrar) that apps talk to
  over IPC (no linking issue there).
- Security updates: a fix in `libbe` means rebuilding every app. Say how
  KansoPorts handles that (rebuild graph, version stamps).
- Update CLAUDE.md's fixed-decision line only after the user accepts the
  recommendation.

### 5. The AOS VFS design for installs, locations and capabilities

Read: `~/Ailang-OS/docs/aos/SANDBOX_JAIL.md`, `~/Ailang-OS/docs/aos/PORTING_FOREIGN.md`,
`~/Ailang-OS/FileTree.ailang`, `~/Ailang-OS/UUIDStore.ailang`,
`~/Ailang-OS/Schema.ailang` (`packages`, `applets`, `files`, `sandboxes`), and
Kanso's `src/kanso/init/Schema.ailang` (Kanso Init already runs PostgreSQL).
The AOS model, briefly:
- `packages` / `applets`: what software exists. `sandboxes`: a POSIX view for one
  package, the principal of a capability. `files` (FileTree, PostgreSQL index plus
  UUID blobs under `/data/blobs`): user documents. `capabilities`:
  `(principal, object, verb)` with verbs read, write, exec, net.
- Two kinds of bytes: user data (FileTree, visible in Tracker) and program-private
  data (quarantined under `/data/sandboxes/<id>/`, not in `files`).
- Phases: v0 directories by convention; v1 mount namespace (read-only system,
  writable upper, jail home and tmp bound in, nothing else, bounding set
  dropped); v2 FUSE projecting user data into the jail with a capability check
  on every open, the grant prompt in the display server and enforcement in the
  supervisor.
- "It can already sandbox apps": check what of v0/v1 exists in AOS today and
  what Kanso must build.

Design how Kanso uses it:
- **Install locations**: where an activated hpkg's files live (system vs user,
  Kanso's `/boot/system` vs `~/config` split mapped onto Kanso paths), recorded
  in `packages`/`applets` rows. How `find_directory` and Deskbar find them.
- **Per-app sandboxes**: every app launched by the registrar (`be_roster->Launch`)
  starts in its own mount namespace with its package read-only, its private data
  quarantined, and only the user paths it holds a capability for. Map Kanso's
  file panels and `B_REFS_RECEIVED` onto capability grants (opening a file
  through a file panel is the grant).
- **Capabilities** for paths, net, devices (camera, microphone), other apps'
  messengers. Where they are stored, who prompts (app_server), who enforces
  (Init's supervisor / the launch path), and how Kanso apps that assume a fully
  visible filesystem keep working.
- Kernel needs (`CONFIG_USER_NS`, `OVERLAY_FS`, `FUSE_FS`, seccomp), coordinated
  with G32's kernel config.
- What stays out: no systemd, logind or D-Bus (SANDBOX_JAIL.md "No systemd").

## Part B: after the user picks

The first batch: the package kit and `package` tool on Kanso, the converter, the
chosen activation method, and 10 Kanso-native apps from HaikuPorts built
statically, installed from hpkg, launched sandboxed, with one capability grant
through a file panel. Pick the 10 from the top-50 list and say why.

## Tests

- Host GTest: hpkg create/list/extract round trip with attributes; the recipe
  classifier on a fixture set; the converter on 5 real recipes; capability
  checks (allowed, denied, granted by file panel) against a test database.
- QEMU guest (own SSH port and monitor socket): install an hpkg, launch the app,
  show it cannot read outside its sandbox and can read a file the user opened
  through its file panel; remove the package cleanly.
- Never install packages or mount anything on the host.

## Done when

- Part A: `PORTS_DESIGN.md` with the five answers, numbers, and recommendations,
  reported for the user's choice.
- Part B: the first batch as above, screendumps, and the 7-item report from
  COMMON.md. ctest passes, `link_probe.sh` 0, `shim_audit.sh` 0 unregistered.
