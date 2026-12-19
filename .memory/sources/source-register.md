# Source Register

Tracks primary sources inspected to populate and verify `.memory/`. Sources are cited by stable ID (`SRC-xxx`).

| ID | Type | Location / Reference | Analyzed | Reliability / Limits | Scope / Use |
|---|---|---|---|---|---|
| SRC-001 | Repo instruction | [CLAUDE.md](../../CLAUDE.md) | 2026-12-19 | High (tracked repo rule) | Terminology, function-map verification, testing entry point |
| SRC-002 | Repo guide | [README.md](../../README.md) | 2026-12-19 | High (public project overview) | Product identity, features, platforms, build steps, legal/licence |
| SRC-003 | Repo guide | [CONTRIBUTING.md](../../CONTRIBUTING.md) | 2026-12-19 | High (tracked contributor contract) | Legal asset boundary, parity invariant, options & hook rules, smoke tests |
| SRC-004 | Test manual | [docs/TESTING.md](../../docs/TESTING.md) | 2026-12-19 | High (Dec 2026 test framework; lines 1-150 read in full) | Per-change, nightly, pre-release tests, switches (`RECOMP_*`), fault triage |
| SRC-005 | Changelog | [CHANGELOG.md](../../CHANGELOG.md) | 2026-12-19 | High (top 60 lines read: 0.8.7–0.8.11) | Current version `0.8.11`, recent features/fixes, semver policy |
| SRC-006 | Fault register docs | [docs/faults/README.md](../../docs/faults/README.md) | 2026-12-19 | High (tracked protocol; `faults.tsv` counted: 452 lines) | Fault register schema, site dashboard sync (`site_dashboard` ctest) |
| SRC-007 | Server docs & manifest | [server/README.md](../../server/README.md), [server/package.json](../../server/package.json) | 2026-12-19 | High (full read) | Cloudflare Worker lobby/relay contract v1, privacy rules, free-plan limits, test commands |
| SRC-008 | Git & workspace state | `git status`, `git log -n 10`, `git diff`, `git remote -v` | 2026-12-19 | Direct observation (`HEAD dc987c31`, `main`) | Branch/remote, recent commits, uncommitted local edits in `CMakeLists.txt` and `tools/recomp/recomp.py` |
| SRC-009 | Directory & file counts | Root, `src/`, `tools/recomp/`, `docs/specs/` (30), `docs/research/` (225+ files), `tests/` (41 dirs) | 2026-12-19 | Structural inventory (not exhaustive code audit) | System architecture, domain boundaries, coverage scope |
| SRC-010 | Ignore config | [.gitignore](../../.gitignore) | 2026-12-19 | Direct observation | Build artifacts (`build/`, `build-*/`), `.claude/` ignored |
| SRC-011 | User directive | User prompt (`2026-12-19`) | 2026-12-19 | Authorized local workspace intent | Local optimization goal ("light and fast") and Windows 11 / i9-13900HK target hardware spec |
| SRC-012 | License texts | [LICENSE](../../LICENSE), [mbedtls-LICENSE.txt](../../packaging/licences/mbedtls-LICENSE.txt) | 2026-12-19 | High (full GPL-3.0 §0–§8 read + `README.md` legal section) | GPL-3.0 attribution, modification notices (§5), Corresponding Source (§6), CC BY 4.0 maps, Apache-2.0 mbedTLS |
| SRC-013 | User directive | User fork setup prompt (`2026-12-19`) | 2026-12-19 | Authorized Git/OSS governance intent | Fork URL (`bcrbas/cm0102-bosman-edition-BCR`), branch layout, worktree strategy, no unapproved pushes/resets |

## Coverage & unexamined areas (as of 2026-12-19)
- **Not exhaustively read**: Individual C files in `src/recomp_rt/win/` (737 files), individual Python modules in `tools/recomp/` (57 files), full contents of `docs/specs/` (30 files) and `docs/research/` (225+ files), full `CMakeLists.txt` (121 KB), and `tests/` scripts.
- **Policy**: Expand into primary files on demand using domain indexes and targeted search (`rg`/grep), rather than pre-loading into memory.
