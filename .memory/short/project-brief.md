# Project Brief

- **Scope**: Repository-wide (`cm0102-bosman`) + local optimization workspace
- **Last substantial update**: `2026-12-19`
- **Sources**: `SRC-002` ([README.md](../../README.md)), `SRC-003` ([CONTRIBUTING.md](../../CONTRIBUTING.md)), `SRC-005` ([CHANGELOG.md](../../CHANGELOG.md)), `SRC-011` (User directive `2026-12-19`)

## Identity & Purpose
- **Upstream project (`observed`)**: **CM 01/02: Bosman Edition** — an unofficial, open-source native C recompilation of *Championship Manager 01/02* (v3.9.68, ~9,400 32-bit x86 functions) built for macOS, Windows (64-bit), and Linux/Steam Deck without emulation or Wine. Includes multi-season rules (2001/02–2026/27), widescreen UI, 40+ opt-in rule options, and online/LAN multiplayer via a Cloudflare Worker lobby/relay.
- **Local workspace objective (`approved`, `SRC-011`, `2026-12-19`)**: Maximize game performance ("light and fast") on the user's modern Windows 11 x64 machine (Intel Core i9-13900HK, 14C/20T — 6 P-cores + 8 E-cores, 24 MB L3, 32 GB RAM, 1 TB NVMe SSD) using the full source and native/recompiler pipeline.

## Target Audience & Environment
- **Local primary target (`approved`, `SRC-011`)**: Windows 11 x64, Intel Core i9-13900HK (6P+8E / 20 logical processors, 24 MB L3), 32 GB RAM, 1 TB NVMe SSD.
- **Upstream platforms (`observed`, `SRC-002`)**: macOS 11+ (Apple silicon & Intel), Windows 10/11 64-bit, Linux 64-bit / Steam Deck.

## In Scope
- Recompiler (`tools/recomp/`), C runtime & native replacements (`src/recomp_rt/`), build pipeline (`CMakeLists.txt`, PGO/compiler flags, native C rewrites), and performance profiling/benchmarking on Windows 11 x64.
- Preserving upstream correctness, checked hooks, and fault/test discipline.

## Out of Scope
- Committing any original game binary, data, graphics, logo, or saved games (`INV-001`).
- Deploying upstream releases or Cloudflare Worker production changes without explicit maintainer/user authorization.

## Open Gaps
- See [open-questions.md](open-questions.md) (`OQ-001`: strict `--same-save` parity vs. opt-in speed tradeoffs for local optimizations; `OQ-002`: exact local Windows build/toolchain flags in `build-win/`).
