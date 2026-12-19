# ADR-0003 — Open-Source Fork Workflow, Git Worktrees & License Compliance

- **ID**: `ADR-0003`
- **Date**: `2026-12-19`
- **Scope**: Repository-wide Git workflow, open-source licensing, multi-agent coordination, and IP hygiene
- **Status**: `approved`
- **Authority / Source**: User directive (`SRC-013`, `2026-12-19`), [LICENSE](../../../LICENSE), [README.md](../../../README.md), [CONTRIBUTING.md](../../../CONTRIBUTING.md) (`SRC-012`)
- **Supersedes / Superseded by**: none

## Problem
The local workspace (`c:\DEV\cm0102-bosman`) was cloned directly from `maxevans60/cm0102-bosman-edition` and holds uncommitted Windows build fixes plus Project Memory 2.0 files. Before starting parallel Windows performance optimizations, the repository must point to the user's GitHub fork (`bcrbas/cm0102-bosman-edition-BCR`), protect upstream from accidental pushes, enforce license and proprietary-asset boundaries, and allow multiple agents to work concurrently without merge conflicts or lost work.

## Alternatives Considered
- Single working tree with shared branches: rejected because parallel agents conflict on build directories, `HEAD`, and hub files (`CMakeLists.txt`, `options.c`, `.memory/short/*`).
- Re-cloning from the fork: rejected (explicitly forbidden) — risks losing local Windows build fixes, `build-deps/`, `build-win/`, and `.memory/`.
- Putting `.memory/`, `.agents/`, and `AGENTS.md` on `main` or in upstream PRs: rejected to keep `main` as a clean upstream mirror and PRs strictly minimal. Versioned on `dev/windows-performance` only (`OQ-005` resolved `2026-12-19`) after full security/privacy audit so accumulated project intelligence persists across agents and machines.

## Decision & Rationale

### 1. Remotes & Safety Guards
- `origin`: `https://github.com/bcrbas/cm0102-bosman-edition-BCR.git` (fetch & push — user's fork).
- `upstream`: `https://github.com/maxevans60/cm0102-bosman-edition.git` (fetch), push URL set to `no_push` to prevent accidental pushes to the original repository.
- Preserve full Git commit history and original author credits (`maxevans60` and contributors). No pushes, destructive merges, resets, rebases, or force pushes without explicit user authorization.

### 2. License, Attribution & IP Obligations (`SRC-002`, `SRC-003`, `SRC-012`)
- **GPL-3.0 (project code from v0.6.0+; CC0 1.0 up to v0.5.0)** — [LICENSE](../../../LICENSE):
  - Keep `LICENSE`, copyright notices, and original commit authorship intact.
  - Modified distributed versions must carry prominent notices stating modifications and a relevant date (§5a) and remain licensed under GPL-3.0 (§5b–c).
  - Any binary/installer distribution must provide machine-readable Corresponding Source on equivalent terms (§6d, §6a–e).
  - Add no further restrictions (§7, §10); upstream PRs follow GPL-3.0 inbound=outbound.
- **CC BY 4.0 (reverse-engineering maps)** — `docs/research/function-map/` and `docs/research/data-map/`: preserve attribution to `cm0102-function-map`, license link, and note any changes.
- **Third-party libraries (GPLv3-compatible, keep notices on binary distribution)**:
  - mbedTLS `3.6.7` (Apache-2.0, [mbedtls-LICENSE.txt](../../../packaging/licences/mbedtls-LICENSE.txt))
  - Monocypher `4.0.3` (BSD-2-Clause or CC0, fetched in [CMakeLists.txt](../../../CMakeLists.txt))
  - SDL2 `2.32.10` (zlib license, local `build-deps/SDL2-2.32.10/`)
- **Proprietary assets (`INV-001`, never commit or publish)**: `cm0102.exe`, `cm0102_GDI.exe`, `CM0102.iso`, `cm0102_3968.exe`, generated C shards (`build-*/recomp/gen/*.c`), original game data/pictures/sounds/logos, saves, and Update Team databases belong to Sports Interactive / SEGA / Eidos / Square Enix / CM 01/02 Update Team. Preserve the unofficial fan-project disclaimer.

### 3. Branch Topology
- `main`: fast-forward-only mirror of `upstream/main` (never commit directly; currently `dc987c31`).
- `fix/windows-build`: minimal native Windows build fixes (`CMakeLists.txt`, `tools/recomp/recomp.py`, `src/recomp_rt/win/update_now_win.c`, `.gitignore`) — upstream PR candidate.
- `dev/windows-performance`: fork integration branch for Windows x64 / i9-13900HK optimizations and versioned Project Memory 2.0 / agent rules (`AGENTS.md`, `.agents/`, `.memory/` — fork-only, never merged into `main` or upstream PRs).
- Short-lived topic branches:
  - `perf/<topic>` branched from `dev/windows-performance`
  - `fix/<topic>` branched from `main` (upstream-bound) or `dev/windows-performance`
  - `pr/<topic>` clean branch created from `upstream/main` containing only cherry-picked/rebased upstream-ready commits (zero fork-only config, zero `.memory/` files).

### 4. Multi-Agent Git Worktrees Strategy
- Root sibling folder outside the repo (short Windows paths): `C:\DEV\cm0102-wt\<slug>\`.
- One branch per worktree; example creation (only when explicitly starting parallel work):
  - `git worktree add C:\DEV\cm0102-wt\<slug> -b perf/<slug> dev/windows-performance`
- Zero-copy shared `build-deps` via Windows directory junction inside each worktree:
  - `New-Item -ItemType Junction -Path build-deps -Target C:\DEV\cm0102-bosman\build-deps`
- Isolated `build-win/` per worktree, sharing `ccache` across worktrees for fast incremental rebuilds.
- **Disjoint ownership & single-integrator rule**: assign separate files/modules per agent. Hub files (`CMakeLists.txt`, `src/recomp_rt/win/options.c`, `.memory/short/*`) have a single integrator (coordinator). Parallel workers write only isolated `.memory/tasks/TASK-<ID>.md` and `.memory/long/events/YYYY/MM/EVT-<ID>.md` records; coordinator integrates into `dev/windows-performance` and updates short memory.

### 5. Ignore Strategy (`.gitignore` vs `.git/info/exclude`)
- Tracked [.gitignore](../../../.gitignore) holds upstream-safe patterns: Windows build outputs (`*.exe`, `*.dll`, `*.obj`, `*.lib`, `*.pdb`, `*.ilk`, `*.exp`, `*.res`), game assets/saves (`*.iso`, `*.sav`, `clean-*/`), profiling/PGO logs (`*.profraw`, `*.profdata`, `*.gcda`, `*.gcno`, `perf.data*`, `run-logs/`), secrets (`.env`, `.env.*`, `.dev.vars`, `*.pem`, `*.key`, `*.p12`, `*.pfx`), and `.worktrees/`.
- Local `.git/info/exclude` (shared across all worktrees, zero PR diff) holds defense-in-depth patterns (`*.bin`, `*.dat`, `*.tmp`, `*.rgn`, `*.pic`, `*.pct`, `*.zip`, `*.tar.gz`, `*.tar.bz2`, `*.7z`, `worktrees/`). `.agents/`, `.memory/`, and `AGENTS.md` were removed from `.git/info/exclude` (`OQ-005` resolved) so they are versioned exclusively on `dev/windows-performance` (and topic branches forked from it), never on `main` or `pr/*`.

### 6. Upstream Sync & Pull Request Flow (manual, authorization required)
- **Sync `main` from upstream**: `git fetch upstream` -> `git switch main` -> `git merge --ff-only upstream/main` (then push `main` to `origin` only with approval). Rebase/merge `dev/windows-performance` explicitly when authorized.
- **Prepare upstream PR**: create `pr/<topic>` from `upstream/main`, cherry-pick clean commits, verify `CONTRIBUTING.md` rules (`INV-002` `--same-save`, `INV-003` checked hooks, `INV-004` cited `0x<addr>`, `INV-006` `settings.txt` + `tests/options/` for new options, classic + widescreen smoke tests), run pre-push audit (`git status`, `git diff upstream/main..HEAD --stat`, confirm zero game assets/binaries/secrets), then push `pr/<topic>` to `origin` and open PR against `maxevans60/cm0102-bosman-edition` targeting `main`.

## Consequences & Risks
- `upstream` `no_push` prevents accidental writes to the original repo while keeping `main` cleanly fast-forwardable.
- Versioning `.memory/`, `.agents/`, and `AGENTS.md` on `dev/windows-performance` preserves cross-agent and cross-environment continuity; always build upstream PRs on `pr/<topic>` branched from `upstream/main` using cherry-picks (never merge `dev/windows-performance` into `main` or upstream PRs).
- `git worktree` shares `.git/` config, remotes, and `.git/info/exclude` automatically, so ignore guards apply to every agent worktree.

## Affected Invariants & Links
- Invariants: `INV-001`, `INV-002`, `INV-003`, `INV-004`, `INV-006`, `INV-009` ([invariants.md](../../short/invariants.md))
- Active index: [decisions-active.md](../../short/decisions-active.md)
- Open question: `OQ-005` ([open-questions.md](../../short/open-questions.md))
- Event: [EVT-20261219-fork-oss-infra](../events/2026/12/EVT-20261219-fork-oss-infra.md)
