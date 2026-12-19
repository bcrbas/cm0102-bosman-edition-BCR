# Domain: Release, Packaging & Site

- **Scope**: Multi-platform installers (macOS/Windows/Linux), auto-updater (Sparkle / Windows installer), static site, and CI workflows
- **Last substantial update**: `2026-12-19`
- **Primary paths**: `packaging/`, `tools/release/`, `tools/site/`, `site/`, `.github/workflows/`, `tests/update/`, `tests/packaging/`, `docs/specs/2026-12-09-game-updates-spec.md`
- **Depends on**: All other domains
- **Global owners**: [invariants.md](../../short/invariants.md) (`INV-001`, `INV-007`), [constraints-risks.md](../../short/constraints-risks.md)

## Key Contracts & Entry Points
- **Release script**: `tools/release/make_release.sh`, `tools/release/update_dry_run.sh`.
- **Site dashboard**: `tools/site/make_dashboard.py` generates `site/status.json` and `site/status.html` from `docs/faults/faults.tsv` and `site/sweeps.json` (checked by `ctest -R site_dashboard`).
- **Signing & publishing**: Uses `MAC_SIGN_ID` / `MAC_NOTARY_PROFILE` (logical env vars only; never record secrets). Upstream publishes require explicit maintainer approval.
