# EVT-20261219-win-infra-build — Native Windows Build & Baseline Infrastructure

- **Event ID**: `EVT-20261219-win-infra-build`
- **Date**: `2026-12-19T16:48:47Z`
- **Type / Domain**: `implementation / recompiler-runtime`
- **Task**: `n/a` (infrastructure setup before Phase 1 profiling)
- **Sync status**: `synced`

## Change & Rationale
Cloned `maxevans60/cm0102-bosman-edition` (`main`, `dc987c31`, pre-release `0.8.11`) into `c:\DEV\cm0102-bosman` with `core.longpaths=true` and `core.autocrlf=false`, installed a native Windows MSYS2 MINGW64 build toolchain, prepared gitignored external build dependencies in `build-deps/`, applied three minimal native-Windows build compatibility fixes, statically compiled `build-win/cm0102_recomp.exe`, and verified runtime correctness and save determinism.

Three native-Windows build blockers were resolved minimally:
1. `recomp.stamp` expanded all `src/recomp_rt/win/*.c` paths into `--runtime` flags on one line (33,047 chars), exceeding `cmd.exe`'s 8,191-char limit. Fixed via `--runtime-list` file passing in `CMakeLists.txt` and `tools/recomp/recomp.py`.
2. CMake runs Python with `-I` (isolated mode, ignoring `PYTHONUTF8=1`), causing `cp1252` `UnicodeDecodeError` in `recomp.py`. Fixed by adding `-X utf8` to build-time `add_custom_command` Python calls in `CMakeLists.txt` and `encoding="utf-8"` in `tools/recomp/recomp.py`.
3. MSYS2 `mingw-w64-x86_64-headers` 14.0 gates `RRF_SUBKEY_WOW6464KEY` behind `#if (_WIN32_WINNT >= 0x0A00)`. Fixed locally in `src/recomp_rt/win/update_now_win.c` immediately after `#ifdef _WIN32`.

## Affected Paths & IDs
- [CMakeLists.txt](../../../../../CMakeLists.txt) (`--runtime-list` generation + `-X utf8` on build custom commands)
- [tools/recomp/recomp.py](../../../../../tools/recomp/recomp.py) (`--runtime-list` CLI flag + `encoding="utf-8"`)
- [src/recomp_rt/win/update_now_win.c](../../../../../src/recomp_rt/win/update_now_win.c) (`_WIN32_WINNT 0x0A00` guard)
- Gitignored local setup: `build-deps/SDL2-2.32.10/`, `build-deps/game/` (extracted via `C:\msys64\ucrt64\bin\7z.exe` from local `CM0102-Bosman-Edition-0.8.11-Setup.exe` after `C:\Program Files\CM 01-02 Bosman Edition` was no longer present), `build-deps/env.ps1`, `build-win/cm0102_recomp.exe`
- Resolves `OQ-002`

## Sources, Revision & Evidence
- Revision: `dc987c31` + uncommitted local edits (`CMakeLists.txt`, `tools/recomp/recomp.py`, `src/recomp_rt/win/update_now_win.c`) + untracked Memory System 2.0 files (`.agents/`, `.memory/`, `AGENTS.md`)
- Toolchain (MSYS2 MINGW64 at `C:\msys64\mingw64\bin`): GCC `16.2.0`, GNU windres `2.47.20260726`, CMake `4.5.2`, Ninja `1.13.2`, ccache `4.14.4`, NSIS `3.13`, Python `3.14.11` (plus GDB `18.1-4`); system Python `3.12.10` with `capstone 5.0.9` used as `RECOMP_PYTHON`.
- Extraction helper: `mingw-w64-ucrt-x86_64-7zip` (`C:\msys64\ucrt64\bin\7z.exe`, not added to `PATH`; `msys/7zip` hit `7z.dll` `errno=16`).
- Clean game binary check: `build-deps/game/cm0102.exe` SHA256 = `0c78e7da6d0bcb4603fa179449bbe6d1b6b5e1c627a22c445d14d489bd9bff86` (matches `tools/clean_files/manifest.tsv`; 854 files, 957 MB extracted).
- Build output: 11,747 functions, 1,881,683 instructions (1,881,652 handled), 187,495,233 bytes C, `native_tr` 8 roots / 33 inline copies, static `build-win/cm0102_recomp.exe` = 42,498,560 bytes (40.53 MB).
- Build flags observed: `-O3 -DNDEBUG` overridden by per-target `${RECOMP_OPT}` (`-O1`) `-fno-strict-aliasing -fwrapv` (no LTO, no PGO; `CM0102_LTO` is Apple Clang only).

## Validation & Limits
- `cmake --build build-win -j 16 --target cm0102_recomp` -> exit code `0` (final relink after `update_now_win.c` fix: 1m33s).
- Headless self-tests (`SDL_VIDEODRIVER=dummy`, `SDL_AUDIODRIVER=dummy`, `RECOMP_NO_BOX=1`):
  - `RECOMP_QSORT_TEST=1 RECOMP_NATIVE=off`: exit `0` (68,336 sorts/searches, 9,229 hot loops, 16,384 hot dates, 208 ftol, 11,900 call cache, 5,200 turbo windows / 2,858 clubs' days — all `0 differ`).
  - `RECOMP_LAYOUT_TEST=1`: exit `0` (`layout test: the match player records are equal`).
  - `RECOMP_COMP_HISTORY_TEST=1`: exit `0` (`comp history test: ok`).
- `python -X utf8 tests/smoke/smoke_run.py build-win/cm0102_recomp.exe build-deps/game --same-save --days 5 --runs normal,again` -> `PASS`, exit `0`, elapsed `73.82 s` (`normal`: 74 s, 10,366 idle sleeps; `again`: 74 s, 10,374 idle sleeps; byte-for-byte identical).
- Limits: full `ctest` suite is mostly gated behind `if(NOT WIN32)` in `CMakeLists.txt`; only the 3 headless runtime self-tests and 5-day 2-run `--same-save` smoke check were executed. This 5-day `-O1` smoke run is an initial smoke timing, not the formal Phase 1 performance benchmark (`OQ-004`).

## Risks / Next Step
- Investigate why `C:\Program Files\CM 01-02 Bosman Edition` disappeared during setup (user may want to reinstall if playing outside the dev build).
- Keep the 3 minimal Windows-compatibility edits uncommitted until reviewed by the user.
- Proceed to Phase 1 profiling using existing upstream research (`docs/research/2026-12-05-speed-hotspots.md`, `2026-12-05-memory-speed.md`, `2026-12-05-codegen-speed.md`, `2026-12-05-pgo-speed.md`) and confirm `OQ-001` / `OQ-004`.

## Short Memory Links
- [current-state.md](../../../../short/current-state.md)
- [validation-status.md](../../../../short/validation-status.md)
- [open-questions.md](../../../../short/open-questions.md)
- [project-log/2026/2026-12.md](../../../project-log/2026/2026-12.md)
