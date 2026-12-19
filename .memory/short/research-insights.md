# Research Insights

- **Scope**: Reverse engineering, performance research, and fault corpus (`docs/research/`, `docs/faults/`)
- **Last substantial update**: `2026-12-19`
- **Sources**: `SRC-001`, `SRC-004`, `SRC-006`, `SRC-009`

## Existing Research Assets (`observed`)
- **Function map (`docs/research/function-map/`) & Data map (`docs/research/data-map/`)**: CC BY 4.0 reverse-engineered maps of CM 01/02 v3.9.68. **Rule (`INV-004`)**: Function names are hints only — always read the actual function code and cite its `0x<addr>` before relying on it in code or docs.
- **Research corpus (`docs/research/`)**: 225+ dated research notes and topic subdirectories covering UI/rendering, slow screens (`2026-10-16-slow-screens.md`), daily checks (`2026-12-05-daily-checks.md`), full-play (`2026-12-05-full-play.md`), season rules, and online play.
- **Fault register (`docs/faults/faults.tsv`)**: 452 lines (header + ~451 faults) linking symptoms, addresses, root-cause offsets, fixes, guard tests, and `RECOMP_CHECKS` daily checks.

## Performance-Relevant Findings Observed in Docs (`SRC-004`, `observed`)
- **PGO**: `docs/TESTING.md` reports clang PGO (`-DRECOMP_PGO`) delivers **14–17% speedup** with turbo off, with zero behavior change (`observed` upstream figure; not yet verified on Windows/i9-13900HK).
- **Native rewrites (`RECOMP_NATIVE`)**: `docs/TESTING.md` notes planned/landing native C implementations for AI transfer search, match engine, and daily passes, with `RECOMP_NATIVE=check` to verify every write, RNG call, and result against recompiled code.
- **Hotspots hinted by `RECOMP_TURBO` levels (`SRC-004`)**: Shortlist search & position list sorting, club bids/offers loops, background matches, simulated match team selection, and daily staff passes (moods, training injuries, player offers) dominate non-turbo turn time. *(Actionable lead for Phase 1 profiling; must be verified on Windows profiler.)*
- **Coverage overhead**: `-DRECOMP_COVERAGE_BUILD=ON` adds 3–4% per game day; `RECOMP_CHECKS=1` adds <0.3% per day.

## Research Gaps
- Audit `tools/recomp/memory_prefetch.py`, `shortlist_prefetch.py`, `native_from_gen.py`, `tools/pgo/`, and `docs/research/2026-10-16-slow-screens.md` before designing new optimizations (`OQ-003`).
