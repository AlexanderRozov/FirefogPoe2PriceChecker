# GGG compliance

Firefog is an external companion utility, not a bot. Never inspect or modify game memory, inject DLLs, install hooks, automate gameplay, automate trade actions, or impersonate an interactive user session.

## Trade and market data boundaries

- Do not call undocumented or reverse-engineered PoE 2 website endpoints such as `/api/trade2/*` from the application. The fact that a browser frontend or another tool uses an endpoint does not make it a documented public API.
- Do not collect individual player listings by scraping the trade website or replaying its private requests.
- Open the official trade website for manual user-driven searches. The user must perform filtering, inspect listings and initiate any trade themselves.
- The current supported integration target is poe.ninja's documented public PoE 2 economy API: economy leagues, currency exchange overviews and supported item overview categories. Follow its caching guidance, use a descriptive User-Agent, keep request volume low, and tolerate schema changes because the service has no SLA.
- The current desktop league-catalog request is a low-volume bootstrap integration. Before public release, move poe.ninja traffic behind a controlled backend/proxy as its API guidance recommends; preserve HTTP caching/ETag behavior and central request throttling.
- Clearly label economy values as aggregated estimates and retain their source and observation time. Do not present them as exact prices for arbitrary rare items.

## Game interaction

Never inspect or modify process memory, inject DLLs, install hooks, automate gameplay, send automated whispers, or automate purchases/trades.

Clipboard, log parsing, screen capture/OCR, global hotkeys and overlays require separate review against current GGG rules before implementation. This document is an engineering guardrail, not legal advice or a claim of GGG approval.
