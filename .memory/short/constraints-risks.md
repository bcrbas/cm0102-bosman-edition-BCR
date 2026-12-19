# Constraints & Risks

- **Scope**: Repository-wide (`cm0102-bosman`) + local Windows optimization target
- **Last substantial update**: `2026-12-19`
- **Sources**: `SRC-002`, `SRC-003`, `SRC-004`, `SRC-007`, `SRC-008`, `SRC-011`, `SRC-012`, `SRC-013`

## Hard Constraints
- **Legal / IP boundary (`INV-001`, `SRC-012`)**: GPL-3.0 (from 0.6.0; CC0 up to 0.5.0) covers only project-authored code; any distributed modified version must carry prominent modification notices with date (§5a–b) and license the derivative whole under GPL-3.0 (§5c), and binary/installer distributions must supply Corresponding Source (§6d). Function/data maps are CC BY 4.0 (preserve `cm0102-function-map` attribution). Third-party libs (mbedTLS Apache-2.0, Monocypher BSD-2-Clause/CC0, SDL2 zlib) require preserving notices on binary distribution. Original game files (`CM0102.iso`, `cm0102_3968.exe`, generated C shards, databases, saves) must never be committed.
- **Git push safety (`ADR-0003`, `SRC-013`)**: `upstream` push URL is set to `no_push`. Never commit to `main`, never push/merge/reset/force-push without explicit user authorization.
- **Target hardware (`SRC-011`)**: Windows 11 x64, Intel Core i9-13900HK (hybrid 6 P-cores + 8 E-cores, 20 logical processors, 24 MB L3), 32 GB RAM, 1 TB NVMe SSD.
- **Windows shell & CLI specifics (`observed`, `SRC-008`)**:
  - `python` (3.12.10) works; `python3` triggers the Windows Store alias error. Use `python` on this host (keep portable commands documented).
  - Large `--runtime` lists hit Windows CLI length limits (addressed locally by uncommitted `--runtime-list` change in `CMakeLists.txt` and `tools/recomp/recomp.py`).
  - `RECOMP_FORK` is Mac/Linux only (`SRC-004`); use `RECOMP_RESEED` on Windows if replaying seeds.
- **Release & deploy authority (`observed`, `SRC-004`, `SRC-007`)**: Upstream GitHub releases and Cloudflare Worker deploys require explicit maintainer approval ("Max approves every publish"). Local workspace changes stay local unless explicitly authorized.

## Key Risks & Mitigations

| Risk | Impact | Likelihood | Mitigation | Checkpoint |
|---|---|---|---|---|
| Performance optimization silently alters RNG/game state | High (breaks `INV-002`, causes silent data/match divergence) | Medium | Validate every speedup with `smoke_run.py --same-save` and `RECOMP_NATIVE=check` (for native rewrites); never rely on visual inspection alone | Before & after each optimization step |
| Hybrid P-core/E-core scheduling on i9-13900HK causes noisy benchmarks or main-thread throttling | Medium (misleading profiling or lower single-thread speed) | Medium | Measure with consistent power/affinity conditions; test P-core pinning vs OS scheduler explicitly | Phase 1 baseline benchmark |
| Parallelizing stateful x86-recompiled memory breaks determinism or causes data races | High (crashes, corrupted saves, non-deterministic RNG) | High if unguarded | Only parallelize provably independent read/compute phases or isolated buffers; never parallelize shared RNG/state mutations without proof | Before Phase 4 parallelism |
| Uncommitted local edits (`CMakeLists.txt`, `tools/recomp/recomp.py`) overwritten or lost | Medium (breaks local Windows build) | Low | Check `git status`/`git diff` before editing those files; use localized edits only | Every session start |
| Recompiler hook address drift or unverified function-map assumption | High (build failure or wrong behavior) | Medium | Always inspect original function code and cite `0x<addr>` (`INV-004`); use checked hooks (`INV-003`) | Before any hook/native rewrite |
