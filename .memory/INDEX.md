# Memory Index

- **Schema version**: `2.0` | **Project**: `cm0102-bosman` (English) | **Updated**: `2026-12-19`
- **Rules**: [AGENTS.md](../AGENTS.md) · [CLAUDE.md](../CLAUDE.md) · [.agents/rules/memory-governance.md](../.agents/rules/memory-governance.md) · [CONTRIBUTING.md](../CONTRIBUTING.md)
- **Protocol**: [GOVERNANCE.md](GOVERNANCE.md) | **Sources**: [sources/source-register.md](sources/source-register.md) | **Verifier**: [tools/verify_memory.py](tools/verify_memory.py)

## Routes (load minimal safe set)

| Route | Load |
|---|---|
| Query (read-only) | `INDEX.md` + primary source |
| Targeted fix | `current-state`, `invariants`, `active-work`, `validation-status` + domain index |
| Feature / perf / refactor | Fix set + `tasks/<ID>`, `decisions-active`, `constraints-risks`, `architecture-system` |
| Product / scope | `project-brief`, `goals-roadmap`, `product-requirements`, `decisions-active`, `invariants` |
| Research / RE | `research-insights`, `source-register`, `open-questions` + `docs/research/` |
| Debug / fault | `current-state`, `validation-status`, `constraints-risks`, `docs/faults/faults.tsv` |
| Resume / compacted chat | `INDEX.md`, `current-state`, `active-work`, task checkpoint, `invariants`, `git status` |
| Audit / migration | `GOVERNANCE.md`, `INDEX.md`, `long/INDEX.md`, `source-register` |

## Short Memory Owners
- Core: [project-brief](short/project-brief.md) · [current-state](short/current-state.md) · [active-work](short/active-work.md) · [goals-roadmap](short/goals-roadmap.md) · [decisions-active](short/decisions-active.md) · [invariants](short/invariants.md) · [constraints-risks](short/constraints-risks.md) · [open-questions](short/open-questions.md) · [validation-status](short/validation-status.md)
- Active conditional: [product-requirements](short/product-requirements.md) · [architecture-system](short/architecture-system.md) · [research-insights](short/research-insights.md)
- N/A (omitted): `brand-voice-language` (see [GLOSSARY.md](../GLOSSARY.md)), `copy-messaging`, `client-stakeholders`

## Domains (load on demand)
- [recompiler-runtime](domains/recompiler-runtime/INDEX.md) — `tools/recomp/`, `src/recomp_rt/`, `src/cm3/`, `src/si/`, `CMakeLists.txt`, `tools/pgo/`
- [seasons-rules](domains/seasons-rules/INDEX.md) — season/rule modules, `docs/format-file.md`, `docs/faults/`, `tests/seasons/`, `tests/audit/`
- [online-server](domains/online-server/INDEX.md) — `server/`, `src/recomp_rt/host/net_*`, `tests/online/`, `tests/net/`
- [release-packaging](domains/release-packaging/INDEX.md) — `packaging/`, `tools/release/`, `site/`, `.github/workflows/`, `tests/update/`

## History & Templates
- History: [long/INDEX.md](long/INDEX.md) · [2026-12 log](long/project-log/2026/2026-12.md)
- Templates: [event](templates/event.md) · [adr](templates/adr.md) · [task](templates/task.md) · [research](templates/research.md)
