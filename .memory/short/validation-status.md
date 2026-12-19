# Validation Status

- **Scope**: Repository-wide (`cm0102-bosman`)
- **Last substantial update**: `2026-12-19`
- **Note**: Validation results are valid only for the recorded scope, environment, and revision. Code edits in a tested scope mark prior evidence `stale` until re-run.

## Recorded Validations

| Scope | Command / Method | Date | Environment | Revision / Fingerprint | Result | Evidence / Limits |
|---|---|---|---|---|---|---|
| Memory System 2.0 integrity | `python .memory/tools/verify_memory.py` & `--fast` + 6 isolated fixture tests | `2026-12-19` | Windows 11 x64, Python 3.12.10 | `dc987c31` + dirty (`CMakeLists.txt`, `tools/recomp/recomp.py`) + new `.memory/` | `passed` | 30 files, 110 links, 0 errors, 0 warnings; fixture tests verified broken-link, dup-ID, redacted secret heuristic, interrupted-sync detection, orphan-task, and 3-way protocol simulation (heuristic secret check does not guarantee absence; no multi-agent OS lock) |
| Native Windows build (`cm0102_recomp.exe`) | `cmake --build build-win -j 16 --target cm0102_recomp` | `2026-12-19` | Windows 11 x64, MSYS2 MINGW64 GCC 16.2.0, Ninja 1.13.2, SDL2 2.32.10 static, Python 3.12.10 (`capstone 5.0.9`) | `dc987c31` + dirty (`CMakeLists.txt`, `tools/recomp/recomp.py`, `src/recomp_rt/win/update_now_win.c`) | `passed` | Static `42,498,560` B (`40.53` MB); 11,747 functions, 1,881,683 insns (1,881,652 handled), `native_tr` 8 roots / 33 inline copies; default `RECOMP_OPT=-O1`, no LTO/PGO; [EVT-20261219-win-infra-build](../long/events/2026/12/EVT-20261219-win-infra-build.md) |
| Headless runtime self-tests (`qsort6`, `layout_reads`, `comp_history`) | `RECOMP_QSORT_TEST=1 RECOMP_NATIVE=off`, `RECOMP_LAYOUT_TEST=1`, `RECOMP_COMP_HISTORY_TEST=1` with dummy SDL drivers | `2026-12-19` | Windows 11 x64, `build-win/cm0102_recomp.exe` | `dc987c31` + local Win fixes | `passed` | All 3 exited `0`; `qsort6` 0 differ across 68,336 sorts/searches, 9,229 hot loops, 16,384 hot dates, 208 ftol, 11,900 call cache, 5,200 turbo windows / 2,858 clubs' days; `layout_reads` equal; `comp history test: ok` |
| `ctest` suite (`build-win/`) | `ctest` in `build-win/` | — | Windows 11 x64 | `dc987c31` + local diff | `not-run` | Most `add_test` entries in `CMakeLists.txt` are gated behind `if(NOT WIN32)` |
| Base-game parity (`--same-save`, 5-day smoke) | `python -X utf8 tests/smoke/smoke_run.py build-win/cm0102_recomp.exe build-deps/game --same-save --days 5 --runs normal,again` | `2026-12-19` | Windows 11 x64, i9-13900HK, `-O1` | `dc987c31` + local Win fixes | `passed` | `PASS` in `73.82 s` wall-clock (`normal`: 74 s, 10,366 idle sleeps; `again`: 74 s, 10,374 idle sleeps; byte-for-byte identical). Initial 5-day smoke only; full suite & formal benchmark pending |
| Online server tests (`server/`) | `cd server && npm test` | — | Windows 11 x64, Node v24.14.1 | `dc987c31` | `not-run` | Not touched during memory bootstrap |
| Windows i9-13900HK perf baseline | *(TBD in Phase 1)* | — | Windows 11 x64, i9-13900HK | — | `not-run` | Primary benchmark not yet established (`OQ-004`) |
| Security & privacy audit (`AGENTS.md`, `.agents/`, `.memory/`) | Regex + manual scan for PII, user paths, emails, secrets, tokens, keys, and binary/game files + `python .memory/tools/verify_memory.py` | `2026-12-19` | Windows 11 x64, PowerShell + Python 3.12.10 | `dev/windows-performance` (`f82424a0` + 35 agent/memory text files) | `passed` | 35 text files, 0 secrets/tokens/keys, 0 usernames/emails/user-profile paths, 0 proprietary game assets/binaries; heuristic regex limit documented in [EVT-20261219-fork-publish-memory](../long/events/2026/12/EVT-20261219-fork-publish-memory.md) |

## Known Upstream Test Traps (`observed`, `SRC-004`)
- Turbo (`RECOMP_TURBO`) and turbo-off legs play different games; never mix their handed-on checkpoint saves.
- `RECOMP_FORK` is Mac/Linux only; not available on Windows.
- `RECOMP_NATIVE=check` compares recompiled vs. native writes, random calls, and results (when native code is active).
- `-DRECOMP_COVERAGE_BUILD=ON` adds 3–4% overhead per game day; never benchmark a coverage build.
- PGO (`-DRECOMP_PGO=<file.profdata>`) is reported by `docs/TESTING.md` as 14–17% faster with turbo off (upstream observation, not yet measured on this Windows i9-13900HK host).
