# Exiled Exchange 2 feature gap analysis

Reference project: https://github.com/Kvan7/Exiled-Exchange-2

This document compares the current FirefogPoe2PriceChecker implementation with the user-facing price-check workflow in Exiled Exchange 2. It is a feature and architecture reference, not a plan to copy EE2 source code or assets.

## Current state

The application currently parses a clipboard item string into a small normalized model (name, base type, rarity, item level), stores up to 32 recent checks, and exposes local-history search. The Price Check action does not query a market provider and does not calculate a price. There is no league model or league selector. The overlay is a separate basic Win32/GDI panel.

## Functional gaps

| Area | Exiled Exchange 2 reference | Current application | Required work |
|---|---|---|---|
| League | Loads trade leagues, persists selection, supports private league identifiers | Missing | League provider, selected league in config, selector UI, refresh/invalidation on change |
| Item parsing | Detailed item model, category, properties, explicit/implicit/crafted modifiers, special item cases | Basic name/base/rarity/item-level parser | Expand parser and game-data-driven metadata |
| Modifier filters | Exact and pseudo-stat presets, selectable modifiers, min/max roll ranges | Missing | Stat catalog, modifier-to-trade-stat mapping, preset generation and filter editor |
| Market search | Trade API query, online/stock filters, paged listings and trade links | Missing | Trade client, rate limiter, retries, cancellation, cache, result model |
| Market summary | Price summary, currency conversion and listing context | Missing | Price aggregation with outlier handling and confidence |
| Price trend | poe.ninja sparkline and 7-day change for supported item datasets | Missing | poe.ninja provider and time-series normalization |
| Liquidity | Volume per hour / items per hour and highest-volume currency | Missing | Volume ingestion and display |
| Item editor | Evaluate changes such as augments/catalysts before committing them | Missing | Optional later phase after parser and filters |
| Overlay | Widget manager with move/edit/hide, ordering and multiple widget types | Basic fixed panel | Reusable widget/layout model and editing mode |
| History | Recent item checks and user configuration | Last 32 parsed items | Keep local history; add optional market snapshots separately |

## Price-check workflow to target

1. Capture clipboard text only after an explicit user action/hotkey.
2. Parse into a rich item model without making network requests inside the parser.
3. Resolve the current league and game-data version.
4. Build item-specific filter presets:
   - exact/base-item preset;
   - pseudo-stat preset for combined stats;
   - special presets for uniques and item categories.
5. Let the user enable/disable relevant stats and adjust min/max values.
6. Submit one explicit search request to the selected market provider.
7. Display listing count, price distribution, representative listings, stock/online state and a link to the official trade result.
8. Present poe.ninja market trend/volume as a separate data source, never as an exact valuation of a rare rolled item.

## League subsystem

The league selection belongs to application configuration, not renderer state. The provider should return normalized league records (id, display name, realm, type/status). The selected league id must be persisted. Changing league invalidates league-scoped caches and triggers refresh of league-dependent datasets. Private leagues should be accepted as identifiers even if they are not in the public league list; credentials/authentication are a separate later feature.

## Price analytics model

Do not conflate three different concepts:

- **Reference market trend**: aggregate poe.ninja time-series for a base item/currency where available.
- **Comparable listing distribution**: current Trade API listings filtered by relevant item properties and modifiers.
- **Observed application history**: snapshots collected by this application over time for the selected league and normalized item identity.

For each snapshot store timestamp, league id, source, currency, low/median/high or percentile values, sample/listing count, volume if available, and a quality/confidence marker. Retain source provenance and avoid presenting stale or low-sample values as reliable. A rare item with custom rolls should be valued from comparable listings, not a generic base-item sparkline.

Initial analytics UI:
- compact 7-day sparkline and percent change;
- selectable 24h / 7d / 30d ranges when enough snapshots exist;
- min / median / max and sample count;
- volume/liquidity indicators;
- league and currency context;
- explicit empty/stale/low-confidence states.

## Architecture direction

Keep the C17 application layered:

- Core: normalized item, modifier, league, currency, listing and price-snapshot models; no HTTP, Win32, D3D12 or JSON library dependencies.
- Application: use cases for selecting league, checking item, building filters, searching market, refreshing trend data and recording snapshots.
- Infrastructure: official trade API and poe.ninja adapters, HTTP transport, JSON parsing, caching, rate limiting and persistence.
- Platform: Win32 clipboard/hotkeys/window/overlay only.
- UI: view state and user interaction; no direct API calls.
- Renderer: text and draw-command presentation only.

Use provider interfaces and explicit result/error types. Do not put network calls into Core or the item parser.

## UI review and direction

EE2's price-check window uses a compact title bar with the selected league, an item summary, a trend/price strip, modifier filters, and market results. Its overlay is widget-oriented: widgets can be moved, edited, hidden and restored. Its visual language uses dark neutral panels, restrained accent colors, compact tables, item/currency icons and a dedicated typeface.

For Firefog, keep the native D3D12/Nuklear UI but improve hierarchy:
- top bar: selected league, realm, currency and settings;
- item header: rarity color, name, base type and item level;
- trend strip: current reference price, 7-day change and sparkline;
- filter section: grouped modifiers with clear min/max controls;
- results: compact listing table with price, stock, seller state and age;
- details pane: selected listing and trade-site link.

Avoid putting all settings and market actions into one dense form. Use consistent spacing, readable 14-16 logical-pixel body text, a small set of font weights, and clear focus/hover states.

## Typography

HarfBuzz is a text-shaping engine, not a font family. It converts Unicode text into positioned glyph runs and is useful for complex scripts and advanced shaping. It does not itself rasterize glyphs or fix a low-resolution font atlas.

For this Windows-native application:
- First fix DPI-aware glyph rasterization and avoid scaling a small bitmap atlas after creation.
- Prefer a high-quality UI font such as Segoe UI / Segoe UI Variable or an appropriately licensed bundled font such as Exo 2.
- Keep glyph rasterization size aligned with effective DPI and UI scale.
- If advanced shaping/localization requirements justify it, integrate HarfBuzz with FreeType and feed shaped glyph runs into the renderer; this requires a deliberate text-layout/rendering abstraction and is not a drop-in replacement for Nuklear's default text path.
- Evaluate DirectWrite as the native Windows shaping/rasterization option before adding multiple third-party text dependencies.

## Implementation order

1. Fix startup/window creation failures and establish reliable diagnostics.
2. Rich item parser and versioned game-data catalog.
3. League provider, persisted selection and selector UI.
4. Trade API transport, rate limiter and query/result models.
5. Modifier filters and comparable-listing price check.
6. poe.ninja trend/volume provider and analytics UI.
7. Local time-series snapshots and 24h/7d/30d charts.
8. Widget-based overlay and visual polish.
9. Item editor and advanced market tools.

## Reference implementation areas reviewed

- `docs/quick-start.md`: item-check interaction and pseudo-stat explanation.
- `renderer/src/web/price-check/PriceCheckWindow.vue`: league title interaction and price-check layout.
- `renderer/src/web/background/Leagues.ts`: trade league loading and selected league state.
- `renderer/src/web/price-check/CheckedItem.vue`: presets, filters and trade search orchestration.
- `renderer/src/web/price-check/filters/create-presets.ts`: exact/pseudo/special presets.
- `renderer/src/web/price-check/trends/PriceTrend.vue` and `renderer/src/web/background/Prices.ts`: 7-day trend, sparkline, price and volume data.
- `renderer/src/web/overlay/OverlayWindow.vue`: widget manager and overlay composition.
- `renderer/src/assets/font.css`: Fontin/FrizQuadrata for PoE-styled text and Exo 2 for UI text.

Do not copy EE2 code, fonts or images without independently verifying their licenses and attribution requirements.
