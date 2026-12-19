# Product Requirements

- **Scope**: Repository-wide (`cm0102-bosman`)
- **Last substantial update**: `2026-12-19`
- **Sources**: `SRC-002` ([README.md](../../README.md)), `SRC-003` ([CONTRIBUTING.md](../../CONTRIBUTING.md)), `SRC-005` ([CHANGELOG.md](../../CHANGELOG.md)), `SRC-009` (`docs/specs/`), `SRC-011` (User directive)

## Core Functional Requirements (`observed`)
- **Native execution**: Run CM 01/02 v3.9.68 natively on macOS 11+, Windows 10/11 x64, and 64-bit Linux/Steam Deck with no emulator, CD, or Wine.
- **Base-game fidelity (`INV-002`)**: With 2001/02, 3.9.68, changing rules off, and all rule options off, match results and game decisions must match the original 2002 code byte-for-byte.
- **Seasons & rules**: Support seasons 2001/02–2026/27, changing rules each July (toggleable), 3.9.60/3.9.65/3.9.68 data versions, custom database tile, and 40+ opt-in rule options (all off by default; a save keeps the rules it started with).
- **UI & QoL**: Widescreen 1280x800 (resizable, sharp scaling) and original 800x600 layout; clickable names; attribute/rating colours; Best XI / Assistant; quick result, holiday options, commentary speeds, save backups, keyboard shortcuts.
- **Options consistency (`INV-006`)**: Every option has a row in Bosman Edition Options, a matching comment in `settings.txt`, a matching site entry, and a test in `tests/options/`.
- **Multiplayer**: Cross-platform online, LAN, and VPN play; online server failure must never break LAN/VPN (`INV-008`).

## Local Performance Requirements (`approved`, `SRC-011`, `2026-12-19`)
- **Goal**: Make the game maximally "light and fast" on Windows 11 x64 (Intel Core i9-13900HK: 6P+8E / 20T, 24 MB L3, 32 GB RAM, 1 TB NVMe SSD).
- **Acceptance criteria**: Measurable wall-clock speedups (game-day/season processing, UI/screen responsiveness, load/save times) verified with reproducible benchmarks and correctness checks (see `OQ-001`, `OQ-004`).

## Primary Specifications Index (`observed`, 30 specs in `docs/specs/`)
Notable specs (read on demand; not duplicated here):
- Core/recompiler: `docs/specs/2026-10-14-recompile-spec.md`, `2026-10-16-function-map-spec.md`, `2026-10-17-data-map-and-confidence-spec.md`
- UI/platform: `docs/specs/2026-10-13-screen-manager-spec.md`, `2026-10-13-area-widget-draw-spec.md`, `2026-10-20-windows-dpi-spec.md`
- Seasons/features: `docs/specs/2026-10-16-seasons-0.6.0-spec.md`, `2026-11-12-features-0.8.0-spec.md`, `2026-12-16-manager-style-fix-spec.md`
- Online & updates: `docs/specs/2026-10-27-online-play-0.7.0-spec.md`, `2026-12-09-game-updates-spec.md`
