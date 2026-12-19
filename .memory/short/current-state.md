# Current State

- **Scope**: Repository-wide (`cm0102-bosman`)
- **Last substantial update**: `2026-12-19`
- **Sources**: `SRC-005` ([CHANGELOG.md](../../CHANGELOG.md)), `SRC-008` (`git status` / `git log` / `git diff`), `SRC-011`, `SRC-013`

## Release & Repository Phase (`observed`)
- **Remotes**: `origin` = `bcrbas/cm0102-bosman-edition-BCR` (fetch/push); `upstream` = `maxevans60/cm0102-bosman-edition` (fetch, push=`no_push`).
- **Branches (`v0.8.11`)**: `main` clean at `upstream/main` (`dc987c31`); `fix/windows-build` (`f82424a0`, 2 commits: build fixes + `.gitignore`); `* dev/windows-performance` active (fast-forwarded with `fix/windows-build`, versions `AGENTS.md`/`.agents/`/`.memory/`).
- **Local phase (`approved`, `SRC-011`, `SRC-013`)**: Fork infra, `OQ-005` resolution, and audited memory ready (`ADR-0003`); next is Phase 1 profiling on i9-13900HK.

## Observed Local Workspace State (`SRC-008`)
- **Committed & integrated on `dev/windows-performance` (pushed to `origin` after audit)**:
  - `295a57a6` ([CMakeLists.txt](../../CMakeLists.txt), [tools/recomp/recomp.py](../../tools/recomp/recomp.py), [src/recomp_rt/win/update_now_win.c](../../src/recomp_rt/win/update_now_win.c)): native Windows MSYS2 build fixes.
  - `f82424a0` ([.gitignore](../../.gitignore)): Windows build outputs, assets/saves, profiling, secrets, `.worktrees/`.
  - Fork-only commit on `dev/windows-performance`: `AGENTS.md`, `.agents/`, `.memory/` (`OQ-005` resolved; excluded from `main` and upstream `pr/*` branches).
- **Local gitignored setup (`OQ-002` resolved)**:
  - MSYS2 MINGW64 (`C:\msys64\mingw64\bin`): GCC `16.2.0`, windres `2.47`, CMake `4.5.2`, Ninja `1.13.2`, ccache `4.14.4`, NSIS `3.13`, Python `3.14.11`, GDB `18.1-4`.
  - `RECOMP_PYTHON`: Python `3.12.10` (`capstone 5.0.9`); static SDL2 `2.32.10`; `build-deps/env.ps1`; clean `build-deps/game/` (SHA256 verified).
  - Binary: `build-win/cm0102_recomp.exe` (`40.53` MB static, `RECOMP_OPT=-O1`, no LTO/PGO).
- **Runtimes**: `python` = 3.12.10, `node` = v24.14.1.

## Known Operational Gaps & High-Level Blockers
- Formal Windows perf benchmark not established yet (`OQ-004`); initial 5-day `-O1` smoke timing is 74 s/run.
- Most `ctest` entries are gated behind `if(NOT WIN32)`; 3 headless self-tests + 5-day `--same-save` smoke passed.
- `C:\Program Files\CM 01-02 Bosman Edition` disappeared during setup; dev builds use `build-deps/game/`.
- Inventory existing upstream speedups (`RECOMP_NATIVE`, `RECOMP_PGO`, `memory_prefetch.py`, `shortlist_prefetch.py`) before new optimizations (`OQ-003`).

## Links
- Active tasks & uncommitted work: [active-work.md](active-work.md)
- Roadmap: [goals-roadmap.md](goals-roadmap.md)
- Bootstrap event: [EVT-20261219-bootstrap](../long/events/2026/12/EVT-20261219-bootstrap.md)
- Windows infra & build event: [EVT-20261219-win-infra-build](../long/events/2026/12/EVT-20261219-win-infra-build.md)
- Fork & OSS infra event: [EVT-20261219-fork-oss-infra](../long/events/2026/12/EVT-20261219-fork-oss-infra.md) ([ADR-0003](../long/decisions/ADR-0003-fork-workflow-worktrees-and-licensing.md))
- Fork publish & memory audit: [EVT-20261219-fork-publish-memory](../long/events/2026/12/EVT-20261219-fork-publish-memory.md)
