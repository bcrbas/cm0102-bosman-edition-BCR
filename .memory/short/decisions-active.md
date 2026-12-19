# Active Decisions

- **Scope**: Repository-wide (`cm0102-bosman`)
- **Last substantial update**: `2026-12-19`
- **Note**: Only `approved` decisions appear here. Full rationale and history live in `.memory/long/decisions/ADR-<ID>.md`.

| ID | Scope | Summary | Status | Authority / Source | Link |
|---|---|---|---|---|---|
| ADR-0001 | Local workspace | Optimize CM 01/02: Bosman Edition for maximum speed ("light and fast") targeting Windows 11 x64 on Intel Core i9-13900HK (6P+8E, 20T, 24 MB L3, 32 GB RAM, NVMe) | `approved` | User directive (`SRC-011`, `2026-12-19`) | [ADR-0001](../long/decisions/ADR-0001-windows-i9-optimization-goal.md) |
| ADR-0002 | Memory system | Adopt Project Memory System 2.0 in English (matching repo language) with domain indexes and zero-dependency Python verifier | `approved` | User bootstrap prompt (`2026-12-19`) | [ADR-0002](../long/decisions/ADR-0002-memory-system-2.0.md) |
| ADR-0003 | Git / OSS / Worktrees | Fork workflow (`origin` = `bcrbas/cm0102-bosman-edition-BCR`, `upstream` = `maxevans60/cm0102-bosman-edition` with `no_push`), branch topology, sibling worktrees, `.gitignore`/exclude hygiene, GPL-3.0 compliance | `approved` | User directive (`SRC-013`, `2026-12-19`) | [ADR-0003](../long/decisions/ADR-0003-fork-workflow-worktrees-and-licensing.md) |
