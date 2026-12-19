# ADR-0002 — Adoption of Project Memory System 2.0

- **ID**: `ADR-0002`
- **Date**: `2026-12-19`
- **Scope**: Repository-wide memory & agent governance
- **Status**: `approved`
- **Authority / Source**: User bootstrap prompt (`PROMPT_MEMORIA_PROJETOS_V2.md`, `2026-12-19`)

## Problem
The repository is large (737 runtime C files, 30 specs, 225+ research files, 41 test directories, standalone Cloudflare server) and previously had only a 5-line `CLAUDE.md`, leaving cross-session context, local optimization goals, benchmarks, and invariants dependent on chat history.

## Decision
Install Project Memory System 2.0:
- Root contract in [AGENTS.md](../../../AGENTS.md) preserving all rules from `CLAUDE.md` and `CONTRIBUTING.md`.
- Thin Antigravity adapter in [.agents/rules/memory-governance.md](../../../.agents/rules/memory-governance.md).
- Selective, domain-indexed memory in `.memory/` written in English (matching the repository's established language) with portable relative paths.
- Zero-dependency Python 3 verifier at [.memory/tools/verify_memory.py](../../tools/verify_memory.py).

## Alternatives Considered
- Single flat `AGENTS.md` with full project docs: rejected due to context bloat and volatility.
- Portuguese memory files: rejected because all repo docs, specs, glossary, and commits are in English; user-facing chat remains in Portuguese.

## Consequences & Risks
- Agents must keep `.memory/` synchronized on substantive changes and preserve uncommitted work (`INV-009`).
- Markdown provides advisory coordination, not atomic locks across concurrent agents (documented in [GOVERNANCE.md](../../GOVERNANCE.md)).

## Affected Invariants & Links
- Active index: [decisions-active.md](../../short/decisions-active.md)
- Index: [INDEX.md](../../INDEX.md)
- Event: [EVT-20261219-bootstrap](../events/2026/12/EVT-20261219-bootstrap.md)
