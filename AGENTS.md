# AGENTS.md — CM 01/02: Bosman Edition

CM 01/02: Bosman Edition is a native C recompilation of Championship Manager 01/02 (v3.9.68) for macOS, Windows, and Linux/Steam Deck, using a Python/Capstone recompiler (`tools/recomp/`), an SDL2/host runtime (`src/recomp_rt/`), and a Cloudflare Worker online lobby/relay (`server/`).

## Core project rules (preserved from CLAUDE.md and CONTRIBUTING.md)
- **Domain terminology**: Use the terms defined in `GLOSSARY.md` in code comments and documentation.
- **Function map verification**: Names in `docs/research/function-map/` are hints only. Before any spec, research claim, or code change relies on an original function, read that function's code and cite its address in the doc.
- **Original game assets**: Never commit any part of the original game (code, data, pictures, logo, or saved games).
- **Base-game parity**: No change may alter match results or game decisions in the base game (2001/02, 3.9.68, changing rules off, all rule options off), except team selection by a human player or assistant.
- **Checked hooks & options**: Hook the original binary only via checked mechanisms in `tools/recomp/` (`callbacks.py`, `callsites.py`). Every new feature must be a line in `settings.txt` with a default and a test in `tests/options/`.
- **Testing**: Follow `docs/TESTING.md` for per-change, nightly, and pre-release checks, switches, and traps. Run smoke tests in `tests/smoke/` in classic and widescreen modes before opening a PR.

## Project memory
Versioned memory in `.memory/` is the operational projection of confirmed knowledge; verify primary sources when needed. Do not rely on chat history.
- For any project task, read `.memory/INDEX.md` and follow the minimal safe route; reuse already-loaded files if unchanged. For substantive tasks, read `.memory/short/current-state.md`, `.memory/short/invariants.md`, and relevant active tasks; read `.memory/short/project-brief.md` when identity/scope matters or is unknown.
- Before editing, check local instructions, active decisions (`.memory/short/decisions-active.md`), constraints/risks, dependencies, workspace state (`git status`), and concurrent work in the affected scope. Consult `.memory/GOVERNANCE.md` for migration, conflicts, concurrent writes, recovery, or compaction.
- Do not modify invariants, approved contracts, or other agents'/users' uncommitted work outside authorized scope; record divergences in `.memory/short/open-questions.md` instead of choosing silently.
- For durable work, create/update an identified checkpoint in `.memory/tasks/<TASK-ID>.md` before modifying and at milestones/interruptions. After relevant changes, record a single historical event in `.memory/long/` and update only affected canonical owners, validations, task state, and necessary links. Re-read shared files before publishing; never overwrite concurrent edits.
- No relevant change is complete without delivery verification and memory synchronization; state real limitations. Read-only queries without durable deltas require no log or rewrite. Never load full history by default, never record secrets, and never claim approval or validation without evidence.
