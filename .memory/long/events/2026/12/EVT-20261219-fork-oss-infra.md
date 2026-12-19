# EVT-20261219-fork-oss-infra — Open-Source Fork, Branches, Ignore Hardening & Licensing

- **Event ID**: `EVT-20261219-fork-oss-infra`
- **Date**: `2026-12-19T13:59:00-03:00`
- **Type / Domain**: `decision / repository-governance`
- **Task**: `n/a` (open-source contribution setup prior to optimization workstreams)
- **Sync status**: `synced`

## Change & Rationale
Prepared the existing local repository (`c:\DEV\cm0102-bosman`) to collaborate cleanly via the user's GitHub fork while preserving all uncommitted Windows build fixes, `build-deps/`, `build-win/`, full commit history, and Project Memory 2.0 files. Zero commits, pushes, merges, resets, or stashes were executed.

Actions performed:
- Renamed `origin` -> `upstream` (`https://github.com/maxevans60/cm0102-bosman-edition.git`) with push URL locked to `no_push`.
- Added `origin` -> `https://github.com/bcrbas/cm0102-bosman-edition-BCR.git`, fetched both remotes (`origin/main` and `upstream/main` both at `dc987c31`).
- Created `dev/windows-performance` at `main` (`dc987c31`) and switched `HEAD` to new branch `fix/windows-build` (`dc987c31`), carrying the 3 uncommitted Windows build edits without touching `main`.
- Hardened tracked `.gitignore` with Windows binary outputs, game assets/saves, profiling/PGO logs, secret files, and `.worktrees/`.
- Hardened local `.git/info/exclude` (cross-worktree) with `.agents/`, `.memory/`, `AGENTS.md` (see `OQ-005`), plus additional asset/archive guards.
- Documented GPL-3.0 / CC BY 4.0 / third-party / proprietary asset obligations, branch topology, multi-agent Git Worktrees strategy (`C:\DEV\cm0102-wt\<slug>`), and upstream sync / PR workflow in `ADR-0003`.

## Affected Paths & IDs
- [.gitignore](../../../../../.gitignore) (appended upstream-safe ignore rules)
- `.git/info/exclude` (local cross-worktree ignore rules)
- [ADR-0003](../../../decisions/ADR-0003-fork-workflow-worktrees-and-licensing.md)
- Sources added: `SRC-012`, `SRC-013`
- Open question added: `OQ-005`

## Sources, Revision & Evidence
- Revision: `dc987c31` on `* fix/windows-build` (`main` tracks `upstream/main` at `dc987c31`, `dev/windows-performance` at `dc987c31`)
- Uncommitted tracked edits: `.gitignore`, `CMakeLists.txt`, `src/recomp_rt/win/update_now_win.c`, `tools/recomp/recomp.py`
- Tracked-file audit: `git ls-files` confirmed zero `.exe`, `.dll`, `.iso`, `.sav`, `.dat`, `.bin`, `.env`, `.key`, `.pem`, `.zip`, `.profraw`, `.profdata`, `.obj`, `.lib`, `.pdb`, or `.log` files in the Git index.

## Validation & Limits
- `git remote -v`: `origin` -> fork (fetch/push); `upstream` -> original (fetch) / `no_push` (push).
- `git branch -vv`: `main dc987c31 [upstream/main]`, `dev/windows-performance dc987c31`, `* fix/windows-build dc987c31`.
- `git ls-files -i -c --exclude-standard`: empty output (0 tracked files accidentally ignored).
- `git check-ignore -v build-deps/game/cm0102.exe build-win/cm0102_recomp.exe build-win/recomp/gen/fn_000.c server/.dev.vars .env test.sav test.iso test.profraw .memory/INDEX.md AGENTS.md`: exit `0`, all 10 paths matched expected rules.
- Limits: no commit or push was executed (awaiting explicit user authorization); `.memory/tools/verify_memory.py` is run right after this event write.

## Risks / Next Step
- Decide `OQ-005` (keep `.memory/`, `.agents/`, `AGENTS.md` local-only via `.git/info/exclude`, or publish them on `dev/windows-performance`).
- Review and authorize the initial commit/push of `fix/windows-build` (and optionally `dev/windows-performance`) before spawning parallel optimization worktrees.

## Short Memory Links
- [current-state.md](../../../../short/current-state.md)
- [decisions-active.md](../../../../short/decisions-active.md)
- [constraints-risks.md](../../../../short/constraints-risks.md)
- [open-questions.md](../../../../short/open-questions.md)
- [source-register.md](../../../../sources/source-register.md)
- [project-log/2026/2026-12.md](../../../project-log/2026/2026-12.md)
