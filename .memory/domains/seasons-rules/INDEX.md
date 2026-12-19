# Domain: Seasons, Rules & Faults

- **Scope**: Multi-season rules (2001/02–2026/27), databases, format files, rule options, daily checks, and fault register
- **Last substantial update**: `2026-12-19`
- **Primary paths**: `src/recomp_rt/win/` (season/rule modules), `docs/format-file.md`, `docs/faults/faults.tsv`, `docs/faults/README.md`, `tests/seasons/`, `tests/audit/`, `tests/options/`, `tools/seasons/`, `tools/real_players/`
- **Depends on**: [recompiler-runtime](../recompiler-runtime/INDEX.md)
- **Global owners**: [invariants.md](../../short/invariants.md) (`INV-002`, `INV-006`, `INV-007`), [validation-status.md](../../short/validation-status.md)

## Key Contracts & Entry Points
- **Translated names**: Always read English names via `season_english_name` (`season_english.h`), never raw record names (`SRC-004`).
- **Options parity (`INV-006`)**: Every rule option is off by default, listed in `settings.txt` + Options UI + site, and tested in `tests/options/`.
- **Fault register (`INV-007`)**: Add root-cause rows to `docs/faults/faults.tsv` and regenerate site dashboard (`tools/site/make_dashboard.py`; guarded by `ctest -R site_dashboard`).
- **Change planner & sweeps**: `tests/seasons/test_plan.py`, `fanout_run.py`, `box_report.py`, `box_triage.py`, `tests/audit/state_run.py`.
