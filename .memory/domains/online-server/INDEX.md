# Domain: Online Lobby & Relay

- **Scope**: Cloudflare Worker online lobby/relay (`server/`), game-side network transport, and invite links
- **Last substantial update**: `2026-12-19`
- **Primary paths**: `server/`, `src/recomp_rt/host/net_*.c`, `src/recomp_rt/win/net*.c`, `tests/online/`, `tests/net/`, `docs/specs/2026-10-27-online-play-0.7.0-spec.md`
- **Depends on**: [recompiler-runtime](../recompiler-runtime/INDEX.md)
- **Global owners**: [invariants.md](../../short/invariants.md) (`INV-008`), [constraints-risks.md](../../short/constraints-risks.md)

## Key Contracts & Entry Points
- **API v1 & Hibernation**: See [server/README.md](../../../server/README.md). Relay uses WebSocket Hibernation API (`acceptWebSocket`, `setWebSocketAutoResponse`) to stay within Cloudflare free-plan limits.
- **Privacy (`INV-008`)**: `observability.enabled = false` in `wrangler.jsonc`, no IP logging, no `wrangler tail`, LAN/VPN never broken by server failure.
- **Verification**: `cd server && npm ci && npm test` and `npm run check` (Node 20+; Vitest + `@cloudflare/vitest-plugin`).
- **Deploy**: Requires explicit maintainer approval (`npx wrangler deploy` — never run unasked).
