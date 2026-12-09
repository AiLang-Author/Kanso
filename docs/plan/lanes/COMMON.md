# librenku lanes: rules for every agent

You are one of several agents working on RenkuLin **in parallel**. Each agent
owns one lane of librenku, the Linux/glibc replacement for Haiku's libroot.
Read, in order: `CLAUDE.md`, this file, your lane file, `docs/plan/STUB_AUDIT.md`.
Lane L6 also reads `docs/plan/IPC_TRANSPORT.md`.

## 1. Work in your own worktree, never in ~/RenkuLin

Other agents and the user share `~/RenkuLin`. Set up your own copy:

```bash
cd ~/RenkuLin && git fetch -q origin
LANE=L1            # your lane id from your lane file
WT=~/renku-wt/$LANE
git worktree add "$WT" -b lane/$LANE origin/main
cd "$WT"
git -c protocol.file.allow=always \
    -c submodule.src/haiku-upstream.url=/home/bob/RenkuLin/src/haiku-upstream \
    submodule update --init src/haiku-upstream
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
scripts/link_probe.sh build --lane $LANE      # your starting symbol list
```

Never run `git config` to change submodule URLs (worktrees share the repo
config). Never `git stash` (the stash is shared). Use WIP commits on your branch.

## 2. What you own

- Your directory under `src/renku/libs/librenku/<dir>/` and `<dir>/tests/`.
  Files there are globbed into `librenku.so` and `librenku_tests`; don't edit
  `src/renku/libs/librenku/CMakeLists.txt` to add sources.
- Shared infrastructure you **use** but don't rewrite: `core/IdTable.h` (ID
  tables; read its comment on deletion-while-waiting), `core/Timeout.h` (Haiku
  flags + timeout → deadline; every blocking call uses it).
- If you need to change a shared header (e.g. a wrong declaration in
  `libs/include/renku/kernel/OS.h`), make the smallest fix and match the upstream
  Haiku header in `src/haiku-upstream/headers/`. Say so in your report.

## 3. How to implement

- Exact signatures from the Haiku headers we compile against
  (`src/renku/libs/include/...`), `extern "C"` where they are C declarations.
  Include the header in your .cpp so the compiler checks the signature.
- Haiku semantics come from upstream. Read the userland implementation
  (`src/haiku-upstream/src/system/libroot/os/*`) and, for blocking and error
  behavior, the kernel side (`src/haiku-upstream/src/system/kernel/*`). Match
  return codes exactly. Prefer porting upstream userland code over rewriting it.
- Linux mechanism per CLAUDE.md "Linux syscall strategy". Threads are
  `pthread_create` only, never raw `clone3`.
- Errors (RT-013): POSIX-equivalent status codes are `-errno`. Return
  `B_FROM_POSIX_ERROR(errno)`, never bare `errno`.
- **Unsupported operations return a real error** (`B_NOT_SUPPORTED`,
  `B_UNSUPPORTED`, `B_BAD_VALUE`, ...). Return `B_OK` for something you didn't do
  only when the original semantics are genuinely unnecessary on Linux, and list
  every such case in your report with the reason.
- No stub bodies that only exist to make the linker happy. If you can't
  implement a symbol properly, leave it undefined and explain why in your report.
- **No shoehorning** (CLAUDE.md, same heading). Port the code to the native
  Linux API; don't make Linux look like Haiku or BSD. No shadow headers, no
  redefined system names or numbers, no copied BSD headers, no
  `#ifdef __HAIKU__` bodies left in place. If you find yourself writing a shim,
  stop. Either port the caller, or register the shim in
  `docs/plan/SHIM_REGISTER.md` with an exit plan and say so in your report.
- Your lane file has a "Shims you own" section. Removing those shims is part of
  your lane, not optional cleanup. Delete each register row in the same commit
  that removes the shim.
- Thread safety: every API here is called from many threads at once.

## 4. Tests

- Google Test, in your `tests/` directory, test names prefixed with your lane
  (`TEST(L3_Sem, ...)`). Test the semantics, not just "returns B_OK": counts,
  ordering, timeouts (with tolerances, no flaky sleeps under 20 ms), contention
  with several threads, error codes, deletion while another thread waits.
- `ctest --test-dir build` must pass, all of it, not just your tests.

### 4b. Where you may run things

- **Your own headless QEMU guest only**, with its own SSH port and monitor
  socket. Never the host desktop (no `renku-fbtest`/`renku-hwdemo`, no `--grab`,
  no mounts, no host network changes, no host package installs).
- **The real test PC (`root@10.42.0.240`) is off limits to lanes.** Don't SSH to
  it, push to it (`renku-dev.sh --host`), reboot it, or write its disks. It is
  the one known-good real machine; Claude updates it, or the user does. If your
  work needs a real-hardware check, say so in your report with the exact commands
  and what to look for, and it gets run there for you.
- A lane file that says otherwise (an older one inviting you to test on the PC)
  is overridden by this rule.

## 5. The linker is the project manager

- `scripts/link_probe.sh build --lane $LANE` lists your remaining symbols.
- Your goal: your lane's count goes to 0, or you report exactly what's left and why.
- The total must never rise above `docs/plan/link_baseline.txt`.

## 5b. Lanes that compile new components (servers, apps)

Component lanes (G7–G10) compile Haiku servers and apps the same way the kits
were compiled: copy sources from upstream into `src/renku/servers/<name>/` or
`src/renku/apps/<name>/`, compile, resolve headers, port. Rules on top of the above:

- Build each component as a **static library** `renku_<name>` (everything but
  `main()`), plus an executable target only when `RENKU_LINK_PROGRAMS=ON`
  (default OFF until librenku is complete). The probe picks up the archive
  automatically, so the linker reports what the component needs.
- **Raising the baseline**: adding a component adds undefined symbols. The
  commit that adds an archive may raise `link_baseline.txt` once, by exactly the
  new symbols. Your report lists every new symbol and its owner. Zero
  `unassigned`: add rows to `scripts/link_lanes.tsv`, putting librenku-level
  symbols in the librenku lane that owns that area (L1–L6). Symbols that are
  your own component's business get your lane ID.
- Things the syscall audit says to **delete with their callers**
  (`docs/plan/SYSCALL_AUDIT.md` section 3) are deleted, not stubbed.
- `suspend_thread` on another thread, `_kern_*` debugger/tracing calls, and
  anything in SYSCALL_AUDIT's "Port the callers" table: port the caller.

## 6. Landing your work

```bash
git fetch -q origin && git rebase origin/main
cmake --build build -j"$(nproc)" && ctest --test-dir build
scripts/shim_audit.sh                           # must report 0 unregistered
scripts/link_probe.sh build --update-baseline   # in the same commit
git push origin HEAD:main
```

If the push is rejected or `link_baseline.txt` conflicts: rebase again, take
upstream's version of the baseline, rerun the probe with `--update-baseline`,
and amend your own unpushed commit. Small commits are fine; each must build and
pass tests. Check off your items in `docs/plan/STUB_AUDIT.md` in the same commit.

Commit identity (no Co-Authored-By trailer):

```bash
GIT_AUTHOR_NAME=Ailang-author GIT_COMMITTER_NAME=Ailang-author \
GIT_AUTHOR_EMAIL=bob@pop-os.lan GIT_COMMITTER_EMAIL=bob@pop-os.lan git commit ...
```

Message prefix: your task IDs from your lane file, e.g. `RT-005/L1: ...`.

When everything has landed: `cd ~/RenkuLin && git worktree remove "$WT" && git branch -D lane/$LANE`.

## 7. Report (every time you finish or stop)

Numbers only, no "percent complete":

1. **Unresolved symbols eliminated**: probe total before → after, your lane's
   count before → after, and the list of symbols you resolved.
2. **New dependencies introduced**: libraries linked, upstream files ported
   (paths), new system packages, new shared-header changes.
3. **Source lines**: `git diff --shortstat <start>..HEAD` (added / removed).
4. **Tests**: number added, number passing, full `ctest` result.
5. **API expenditure**: your own token/cost usage for this task as your tooling
   reports it. If it isn't available, say "unknown"; don't estimate.
6. **Deliberate gaps**: every unsupported operation and its error code, every
   case that returns B_OK without doing the work, every remaining symbol.
7. **Shims**: `scripts/shim_audit.sh` findings before → after, register rows
   removed, any row added (with why).
