# ADR-0001 — Local Windows 11 / i9-13900HK Performance Optimization Goal

- **ID**: `ADR-0001`
- **Date**: `2026-12-19`
- **Scope**: Local workspace (`cm0102-bosman`)
- **Status**: `approved`
- **Authority / Source**: Direct user directive (`SRC-011`, `2026-12-19`)

## Problem
The user wants to run CM 01/02: Bosman Edition as fast and responsively as possible ("light and fast") on a modern high-performance Windows laptop, making full use of modern CPU/memory/storage resources rather than leaving performance on the table.

## Decision
Focus local engineering efforts in this workspace on profiling and maximizing runtime/build performance of CM 01/02: Bosman Edition for the target hardware:
- **OS**: Windows 11 x64
- **CPU**: Intel Core i9-13900HK (14 physical cores: 6 P-cores + 8 E-cores; 20 logical processors; 24 MB L3 cache)
- **RAM**: 32 GB
- **Storage**: 1 TB NVMe SSD

## Rationale
The repository contains the full static recompiler (`tools/recomp/`), C runtime (`src/recomp_rt/`), PGO/native infrastructure, and test/parity harness (`docs/TESTING.md`), enabling systematic measurement-driven optimization from compiler/PGO tuning up to native hot-path rewrites and safe parallelism.

## Consequences & Risks
- Must establish a reproducible Windows baseline benchmark before modifying hot code (`OQ-002`, `OQ-004`).
- Must respect base-game parity (`INV-002`) and checked hooks (`INV-003`) unless the user explicitly authorizes an opt-in non-parity mode (`OQ-001`).
- Hybrid P-core/E-core scheduling on i9-13900HK requires careful benchmark discipline.

## Affected Invariants & Links
- Invariants: [INV-002, INV-003, INV-004](../../short/invariants.md)
- Active index: [decisions-active.md](../../short/decisions-active.md)
- Roadmap: [goals-roadmap.md](../../short/goals-roadmap.md)
- Event: [EVT-20261219-bootstrap](../events/2026/12/EVT-20261219-bootstrap.md)
