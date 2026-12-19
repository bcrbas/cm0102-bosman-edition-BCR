# Domain: Recompiler & Runtime

- **Scope**: Static x86-to-C recompiler, C runtime, SDL2/host abstraction, native rewrites, and build/PGO pipeline
- **Last substantial update**: `2026-12-19`
- **Primary paths**: `tools/recomp/`, `src/recomp_rt/`, `src/cm3/`, `src/si/`, `include/`, `CMakeLists.txt`, `tools/pgo/`, `tools/native/`, `tests/native/`, `tests/smoke/`
- **Depends on**: [GLOSSARY.md](../../../GLOSSARY.md), `docs/research/function-map/`, `docs/research/data-map/`
- **Global owners**: [invariants.md](../../short/invariants.md) (`INV-001`..`INV-005`, `INV-009`), [architecture-system.md](../../short/architecture-system.md)

## Key Contracts & Entry Points
- **Checked hooks (`INV-003`)**: `tools/recomp/callbacks.py`, `tools/recomp/callsites.py`, `tools/recomp/recomp.py`.
- **Uncommitted local Windows fix (`INV-009`)**: `--runtime-list` in `CMakeLists.txt` and `tools/recomp/recomp.py`.
- **Performance levers to audit (`OQ-003`)**:
  - `tools/recomp/memory_prefetch.py`, `shortlist_prefetch.py`, `native_from_gen.py`, `native_stubs.py`, `turbo_steps.py`
  - `tools/pgo/make_profile.sh` (`-DRECOMP_PGO_GEN=ON`, `-DRECOMP_PGO`)
  - `src/recomp_rt/rt.c`, `heap.c`, `host/win32.c`, `win/turbo.c`, `win/checks_core.c`
- **Primary verification**: `ctest`, `tests/smoke/smoke_run.py --same-save`, `RECOMP_NATIVE=check` (for native rewrites).
