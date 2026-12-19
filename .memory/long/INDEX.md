# Long Memory Index

Append-only historical record. Do not load full history by default; query by date, domain, ADR ID, or search (`rg`).

## Monthly Logs (event indexes)
- [2026-12](project-log/2026/2026-12.md) — Memory System 2.0 bootstrap and local optimization program setup

## Architecture Decision Records (ADRs)
- [ADR-0001](decisions/ADR-0001-windows-i9-optimization-goal.md) — Local Windows 11 / i9-13900HK performance optimization goal (`approved`)
- [ADR-0002](decisions/ADR-0002-memory-system-2.0.md) — Adoption of Project Memory System 2.0 (`approved`)
- [ADR-0003](decisions/ADR-0003-fork-workflow-worktrees-and-licensing.md) — Open-source fork workflow, Git worktrees, ignore hygiene, and license compliance (`approved`)

## Specialized Subdirectories (created on demand)
- `events/YYYY/MM/` — Canonical individual event records
- `decisions/` — Architecture & strategy decision records
- `implementation/`, `research/`, `incidents/`, `archive/` — Created on demand when volume warrants
