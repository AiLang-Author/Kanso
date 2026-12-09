# Grok 34: RenkuPorts, hpkg packages, static apps, and the AOS VFS (lane PORTS)

Lane: `PORTS`. Starts as a **design study** (like G26), then a first batch.
Directories: new `docs/plan/PORTS_DESIGN.md`, new `src/renku/tools/ports/` (the
recipe converter and builder), the package kit and `package` tool under
`src/renku/kits/package/` and `src/renku/bin/package/`, the install-location and
capability parts of `src/renku/init/` (new files where possible), their tests and
`docs/plan/API_DIFFERENCES.md`. The ports tree itself is the separate
RenkuLin-Ports repository (below).
Task IDs: PKG-001 and up.
Work in `~/renku-wt/PORTS` on branch `lane/PORTS`, from current main.
Read `COMMON.md`, CLAUDE.md, and the AOS documents named below. Commit to
`lane/PORTS` only; push nothing.

## The user's decisions (binding)

1. **Fork HaikuPorts** and batch-fix its recipes for Renku: keep the Haiku GUI
   code, remove the workarounds that exist only because Haiku has libroot instead
   of glibc and no Linux kernel.
2. **Keep hpkg.** Haiku's package format stays the package format.
3. **Apps are statically compiled.**
4. **Use the AOS VFS design** to manage software installs and install
   locations, permissions and capabilities, and app sandboxing.

## Part A: design study (`docs/plan/PORTS_DESIGN.md`)

Answer each question with the options, what each costs, and a recommendation.
Measure where you can. Then stop and report for the user to pick, as G26 did.

### 1. Which recipes matter

HaikuPorts has thousands of recipes. Most exist to make Linux/Unix software
build on Haiku (libraries, CLI tools, autotools patches). On Renku those are
pointless: buildroot already builds the real Linux versions against glibc.
- Classify every recipe (script it; don't do it by hand): **Haiku-native** (uses
  `libbe` or the kits: GUI apps, Haiku frontends, Haiku backends like Gecko's
  `widget/haiku` or Qt's Haiku platform plugin), **portable with a Haiku patch
  set** (the patches are only POSIX workarounds), or **Linux software buildroot
  already has**.
- Only the first group, plus anything buildroot lacks, becomes a RenkuPorts
  recipe. Give the counts and the top 50 by user value.

### 2. The fork and the converter

- Fork: **https://github.com/AiLang-Author/RenkuLin-Ports**, a full-history clone of
  HaikuPorts (`master`), checked out at `~/RenkuLin-Ports`. Remotes: `origin` is
  RenkuLin-Ports, `upstream` is haikuports/haikuports with pushes disabled. Pull
  upstream fixes with `git fetch upstream && git merge upstream/master`. Work
  there on `master` in small commits; no extra branches on GitHub.
- A converter in `src/renku/tools/ports/` that rewrites a recipe for Renku:
  drop `$portPackageLinksDir`/`haiku_devel` assumptions, map `REQUIRES`/
  `BUILD_REQUIRES` names to buildroot packages or RenkuPorts packages, strip
  patches that only paper over libroot (classify each patch hunk: Haiku GUI vs
  POSIX workaround). Batch mode with a report of what it could not decide.
- How recipes build: HaikuPorter (`haikuporter`, Python) runs on Haiku today.
  Port it to run on Linux against the Renku sysroot, or write a small Renku
  driver that reads the same recipe format. Decide.

### 3. hpkg on Linux

Haiku's hpkg is a compressed, attribute-carrying archive that packagefs mounts
read-only and unions per install location.
- Port Haiku's package kit (`src/haiku-upstream/src/kits/package`) and the
  `package` CLI so Renku can create, list and extract `.hpkg` files. These are
  userland and largely portable.
- **Activation without packagefs** (a Haiku kernel filesystem): options are a
  FUSE packagefs, extracting into a VFS-managed location with a database row per
  file, squashfs/erofs images converted from hpkg, or overlayfs layers. Weigh
  attributes (xattrs), atomic install/remove, rollback, boot speed and
  complexity. This choice and part 5 are one decision.
- Repositories and `pkgman`: say what it takes to keep Haiku's repo format
  (`repo` files, checksums, signatures).

### 4. Static apps

The user wants apps statically compiled. CLAUDE.md lists "standard dynamic
linker" as fixed; the user's decision updates it for **apps**. Work out the
real boundaries and recommend:
- What "static" covers: the Renku kits (`libbe`, interface, tracker, media ...)
  and libstdc++ linked into each app, with glibc still dynamic (glibc static
  breaks NSS, `dlopen` and `iconv`), or fully static. Measure app sizes both ways
  for three apps (StyledEdit, Tracker, MediaPlayer) and the image-size effect.
- Things that must stay dynamic or need a design: add-ons loaded with `dlopen`
  (translators, media plugins, input/screen-saver add-ons, Deskbar replicants,
  G22's app modules), and the servers (app_server, registrar) that apps talk to
  over IPC (no linking issue there).
- Security updates: a fix in `libbe` means rebuilding every app. Say how
  RenkuPorts handles that (rebuild graph, version stamps).
- Update CLAUDE.md's fixed-decision line only after the user accepts the
  recommendation.

### 5. The AOS VFS design for installs, locations and capabilities

Read: `~/Ailang-OS/docs/aos/SANDBOX_JAIL.md`, `~/Ailang-OS/docs/aos/PORTING_FOREIGN.md`,
`~/Ailang-OS/FileTree.ailang`, `~/Ailang-OS/UUIDStore.ailang`,
`~/Ailang-OS/Schema.ailang` (`packages`, `applets`, `files`, `sandboxes`), and
Renku's `src/renku/init/Schema.ailang` (Renku Init already runs PostgreSQL).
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
  what Renku must build.

Design how Renku uses it:
- **Install locations**: where an activated hpkg's files live (system vs user,
  Haiku's `/boot/system` vs `~/config` split mapped onto Renku paths), recorded
  in `packages`/`applets` rows. How `find_directory` and Deskbar find them.
- **Per-app sandboxes**: every app launched by the registrar (`be_roster->Launch`)
  starts in its own mount namespace with its package read-only, its private data
  quarantined, and only the user paths it holds a capability for. Map Haiku's
  file panels and `B_REFS_RECEIVED` onto capability grants (opening a file
  through a file panel is the grant).
- **Capabilities** for paths, net, devices (camera, microphone), other apps'
  messengers. Where they are stored, who prompts (app_server), who enforces
  (Init's supervisor / the launch path), and how Haiku apps that assume a fully
  visible filesystem keep working.
- Kernel needs (`CONFIG_USER_NS`, `OVERLAY_FS`, `FUSE_FS`, seccomp), coordinated
  with G32's kernel config.
- What stays out: no systemd, logind or D-Bus (SANDBOX_JAIL.md "No systemd").

## Part B: after the user picks

The first batch: the package kit and `package` tool on Renku, the converter, the
chosen activation method, and 10 Haiku-native apps from HaikuPorts built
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
