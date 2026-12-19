# Goals & Roadmap

- **Scope**: Local optimization program on `cm0102-bosman`
- **Last substantial update**: `2026-12-19`
- **Sources**: `SRC-011` (User directive `2026-12-19`), `SRC-004` ([docs/TESTING.md](../../docs/TESTING.md)), `SRC-002` ([README.md](../../README.md))

## Primary Objective (`approved`, `SRC-011`)
Make CM 01/02: Bosman Edition as fast and lightweight as possible ("light and fast") on the target machine:
- **Target**: Windows 11 x64, Intel Core i9-13900HK (14C/20T: 6 P-cores + 8 E-cores, 24 MB L3), 32 GB RAM, 1 TB NVMe SSD.

## Proposed Execution Phases (`proposed` — refine once baseline is measured)

| Phase | Focus | Key Activities | Success Criteria |
|---|---|---|---|
| Phase 1: Baseline & Audit | Measure before changing | Inspect `build-win/` toolchain/flags, verify `ctest` & `--same-save`, profile hot loops (daily pass, AI transfer/shortlist, match engine, save/load, UI/SDL2 render), audit existing native/PGO/prefetch code | Reproducible Windows benchmark (ms/day, season time, hot-function profile) recorded in `validation-status.md` |
| Phase 2: Build, Codegen & PGO | Zero-behavior-change speedups | Tune compiler flags (LTO/ThinLTO, `-O3`/PGO, native ISA/AVX2 for i9-13900HK, recompiler C codegen efficiency, shard/inline strategy) | Measurable speedup with `100%` `--same-save` byte-for-byte parity |
| Phase 3: Runtime & Native Hot Paths | Algorithmic / native C rewrites | Optimize or natively rewrite hottest recompiled loops (AI transfer search, daily passes, match engine, sorting/searching, memory layout/prefetching, I/O & SDL2 frame pacing) | Major reduction in day/season turn time; verified by `ctest`, `RECOMP_NATIVE=check` (where applicable), and `--same-save` |
| Phase 4: Multi-Core & Modern Hardware | Leverage 6P+8E / 20T & 32 GB RAM | Evaluate safe parallelism (independent per-day/per-match/background tasks, prefetching, caching, I/O async/buffering, P-core affinity) without breaking determinism | Verified speedup on i9-13900HK with zero regressions or crashes |

## Upstream Reference
- Upstream milestones and releases: [CHANGELOG.md](../../CHANGELOG.md) and GitHub milestones (tracked in `README.md`).
