# Architecture & System

- **Scope**: Repository-wide (`cm0102-bosman`)
- **Last substantial update**: `2026-12-19`
- **Sources**: `SRC-002`, `SRC-004`, `SRC-007`, `SRC-008`, `SRC-009`

## High-Level Components (`observed`)
1. **Static Recompiler (`tools/recomp/`)**:
   - Python 3 + `capstone` translator (~57 Python modules) converting ~9,400 32-bit x86 functions from `cm0102.exe` (v3.9.68) into C shards.
   - Checked hook registries: `callbacks.py`, `callsites.py` (`INV-003`).
   - Existing perf-related modules observed in listing (not yet audited in detail, `OQ-003`): `memory_prefetch.py`, `shortlist_prefetch.py`, `native_from_gen.py`, `native_stubs.py`, `turbo_steps.py`, `market_weekly.py`.
2. **Runtime & Feature Layer (`src/recomp_rt/`, `src/cm3/`, `src/si/`, `include/`)**:
   - `src/recomp_rt/rt.c`, `heap.c`, `host/` (`win32.c`, `net_win32.c`, `posix.c`, `net_posix.c`, `link.c`): Replaces Win32 APIs (windows, drawing, files, sound, input, networking) with SDL2 and host OS calls.
   - `src/recomp_rt/win/` (737 files): Feature hooks, season rules, UI extensions, daily checks (`checks_core.c`), turbo (`turbo.c`), coverage (`coverage.c`), and native replacements.
   - `src/cm3/`, `src/si/`, `src/main.c`: Core game/UI/database support and entry points.
3. **Build System (`CMakeLists.txt`, `tools/pgo/`, `tools/clean_files/`)**:
   - CMake 3.20+, C compiler, Python 3 + `capstone`, SDL2.
   - Local uncommitted Windows fix in `CMakeLists.txt` & `tools/recomp/recomp.py` uses `--runtime-list` file (`SRC-008`).
   - Supports PGO (`-DRECOMP_PGO_GEN=ON`, `-DRECOMP_PGO=<file.profdata>`) and coverage (`-DRECOMP_COVERAGE_BUILD=ON`).
4. **Online Lobby & Relay (`server/`)**:
   - Standalone TypeScript Cloudflare Worker + Durable Objects (`Lobby`, `Relay` with WebSocket Hibernation API), tested locally via Vitest + `@cloudflare/vitest-plugin` (Node 20+).
5. **Testing & Quality (`tests/`, `docs/faults/`)**:
   - 41 test subdirectories (`smoke`, `seasons`, `audit`, `options`, `native`, `online`, `net`, `update`, `packaging`, etc.) + `ctest` + fault register (`docs/faults/faults.tsv`, 452 lines).
6. **Packaging & Static Site (`packaging/`, `tools/release/`, `site/`, `.github/workflows/`)**:
   - Multi-platform installers (macOS `.dmg`/Sparkle, Windows `Setup.exe`, Linux `.AppImage`) and static dashboard (`site/status.html`, `site/status.json`).

## Key Commands (`observed`)
- **Configure & build** (adapt `python` on Windows):
  ```
  cmake -S . -B build -DCM0102_EXE=<path/to/cm0102.exe> -DRECOMP_PYTHON=python
  cmake --build build -j --target cm0102_recomp
  ```
- **Core tests**: `ctest` (in build dir), `python tests/smoke/smoke_run.py --same-save`
- **Server tests**: `cd server && npm ci && npm test` (and `npm run check`)
- **Memory verifier**: `python .memory/tools/verify_memory.py [--fast]`

## Fragile Areas (`observed`, `SRC-003`, `SRC-004`)
- Hooked x86 addresses (`callbacks.py`, `callsites.py`) — any mismatch halts build.
- Recompiled memory/RNG state — subtle ordering changes break `--same-save` byte parity.
- Non-English translated names in season code — must read English names via `season_english_name` (`season_english.h`).
- `docs/faults/faults.tsv` ↔ `site/status.json`/`site/status.html` sync (guarded by `ctest -R site_dashboard`).
