# EVT-20261219-fork-publish-memory — Audit, Branch Commits & Memory Versioning on Fork

- **Event ID**: `EVT-20261219-fork-publish-memory`
- **Date**: `2026-12-19T14:03:14-03:00`
- **Type / Domain**: `decision / repository-governance`
- **Task**: `n/a` (authorized publication of fork infrastructure & `OQ-005` resolution)
- **Sync status**: `synced`

## Change & Rationale
Per explicit user directive (`2026-12-19`):
- Resolved `OQ-005`: version `AGENTS.md`, `.agents/`, and `.memory/` exclusively on `dev/windows-performance` in the user's fork (`origin`), keeping `main` as a clean fast-forward mirror of `upstream/main` (`dc987c31`) and excluding agent/memory infrastructure from upstream Pull Requests.
- Removed `.agents/`, `.memory/`, and `AGENTS.md` from `.git/info/exclude` while preserving all local defense-in-depth asset/archive/worktree ignore rules.
- Separated Windows build fixes (`295a57a6`) and `.gitignore` hardening (`f82424a0`) into distinct commits on `fix/windows-build`, then fast-forward integrated `fix/windows-build` into `dev/windows-performance`.
- Audited all 35 text files in `AGENTS.md`, `.agents/`, and `.memory/` before committing and pushing to `origin` (zero secrets, tokens, keys, passwords, personal emails, usernames, personal user-profile paths, or proprietary game assets/binaries).
- Authorized pushes target ONLY `origin` (`fix/windows-build` and `dev/windows-performance`); `upstream` remains locked to `no_push` and zero Pull Requests were opened.

## Affected Paths & IDs
- [CMakeLists.txt](../../../../../CMakeLists.txt), [tools/recomp/recomp.py](../../../../../tools/recomp/recomp.py), [src/recomp_rt/win/update_now_win.c](../../../../../src/recomp_rt/win/update_now_win.c) (commit `295a57a6`)
- [.gitignore](../../../../../.gitignore) (commit `f82424a0`)
- [AGENTS.md](../../../../../AGENTS.md), `.agents/`, `.memory/` (fork-only commit on `dev/windows-performance`)
- [ADR-0003](../../../decisions/ADR-0003-fork-workflow-worktrees-and-licensing.md)
- Resolves `OQ-005`

## Sources, Revision & Evidence
- `main` / `upstream/main`: `dc987c31`
- `fix/windows-build`: `295a57a6` (build fixes), `f82424a0` (`.gitignore`)
- `dev/windows-performance`: fast-forwarded to `f82424a0`, followed by the audited fork-only memory & agent commit.
- Note: Git commit headers naturally use the user's configured global `user.name` / `user.email`; no personal email or username appears inside tracked file contents.

## Validation & Limits
- Full read-only content & filename audit on `AGENTS.md`, `.agents/`, and `.memory/` (zero PII, zero credentials/tokens, zero game assets/binaries).
- `python .memory/tools/verify_memory.py` (full mode) executed prior to commit and push.
- `git diff --name-only upstream/main..fix/windows-build` restricted to 4 files (`CMakeLists.txt`, `tools/recomp/recomp.py`, `src/recomp_rt/win/update_now_win.c`, `.gitignore`).
- `git diff --name-only fix/windows-build..dev/windows-performance` restricted to `AGENTS.md`, `.agents/**`, `.memory/**`.
- Limits: automated regex secret/PII scans are heuristic; manual review confirmed all matched words (`secret`, `token`, `password`, `@cloudflare/...`) are documentation prose or package scopes.

## Risks / Next Step
- Always branch upstream PRs as `pr/<topic>` from `upstream/main` via cherry-pick — never merge `dev/windows-performance` into `main` or an upstream PR.
- Proceed to Phase 1 Windows performance baseline & profiling on `dev/windows-performance` (or sibling worktrees under `C:\DEV\cm0102-wt\<slug>`).

## Short Memory Links
- [current-state.md](../../../../short/current-state.md)
- [open-questions.md](../../../../short/open-questions.md)
- [validation-status.md](../../../../short/validation-status.md)
- [project-log/2026/2026-12.md](../../../project-log/2026/2026-12.md)
