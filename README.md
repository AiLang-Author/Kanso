# Renku OS

A Linux-native operating system with Haiku's userland UX.

## Architecture

- **Kernel**: Linux (unmodified)
- **Libc**: glibc (standard)
- **Binary format**: native ELF, x86-64
- **Target**: x86-64 (ARM64 deferred)

Renku replaces Haiku's kernel-level primitives with Linux equivalents:

| Haiku primitive | Renku replacement |
|---|---|
| Ports (IPC) | Unix domain sockets |
| Areas (shared memory) | POSIX shm_open/mmap + SCM_RIGHTS |
| Threads/semaphores | pthreads |
| Jam build system | CMake |
| Typed attributes | xattr |
| Node monitoring | inotify |

## Project status

**Planning phase** — 84 active tasks across 11 milestones, ~265.5 person-days estimated.

See [docs/plan/MASTER_PLAN.md](docs/plan/MASTER_PLAN.md) for the full migration plan.

## Repository layout

```
docs/
  plan/           # Master plan, task graph, manifests
    agents/       # Per-agent task breakdowns (JSON)
  analysis/       # Dependency analysis from Haiku source audit
  bridge-archive/ # Historical docs from the Haiku-Linux bridge prototype
src/              # Source code (migration target)
scripts/          # Build and automation scripts
config/           # Configuration files
```

## License

TBD
