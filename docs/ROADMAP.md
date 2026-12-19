# Roadmap

## Foundation
- [x] C17/CMake base and IDE presets.
- [x] Win32 window shell and message dispatch.
- [x] Backend abstraction and initial DX12/Vulkan API bootstrap.
- [x] DX12 device, direct command queue, command allocators and command list.
- [x] DX12 flip-model swap chain, RTVs, frame fences and present loop.
- [x] DX12 resize handling and orderly GPU wait during shutdown.
- [x] Typed and validated configuration for renderer, language, theme and UI scale.
- [x] Persist renderer preference, language, theme, scale and window behavior in AppData.
- [x] Win32 notification-area icon with Open, Settings and Exit actions.
- [x] Hide-on-minimize and close-to-tray behavior, start minimized and always-on-top preferences.
- [x] Persist the last 32 recent item checks with versioned, bounded records.
- [ ] Expose a renderer selector after Vulkan presentation is implemented.

## User interface
- [x] Shared Nuklear UI with Price Check, Item Search, Recent Checks and Settings pages.
- [x] Clipboard Paste, Clear and UTF-8 multiline item input.
- [x] Parse copied item text into a normalized item model.
- [x] Search recent checks by item text and rarity.
- [x] Reopen recent items and clear saved history.
- [x] Language preference, dark/light theme and UI scale settings.
- [x] Tray/window behavior settings and clear-history confirmation preference.
- [x] Ctrl+1..4 page shortcuts and Nuklear Tab keyboard focus navigation.
- [x] Split Settings into dedicated General, Appearance, Window, Overlay, Hotkeys, Data and Diagnostics sections.
- [x] Dark/light palettes and DPI-specific Segoe UI fonts.
- [x] Oversampled font atlas with integer effective-pixel sizes to reduce bitmap scaling blur.
- [ ] Replace the current codepoint-only text path with a shaped-glyph pipeline (DirectWrite or HarfBuzz + FreeType) after the renderer supports positioned glyph IDs.
- [x] Per-monitor-v2 DPI awareness and DPI-scaled layout metrics.
- [x] Persist overlay position, opacity, click-through preference and per-element visibility settings.
- [x] Implement the separate layered Win32 overlay window, topmost lifecycle and DPI-aware placement.
- [x] Render local item information and explicit provider/status text with GDI.
- [x] Apply opacity, click-through, drag-to-reposition and per-element visibility preferences.
- [ ] Add richer overlay widgets, custom layout presets and interactive panels.
- [x] Editable global hotkeys with modifier capture, duplicate validation, Win32 RegisterHotKey lifecycle and OS registration error reporting.
- [ ] Diagnostics file logging, severity filtering, error viewer and log retention.
- [ ] Localization resources and translated UI strings.
- [ ] Item detail view and richer search filters.
- [ ] Tooltips, accessible focus indicators and complete shortcut help.

## Rendering
- [x] DX12 clear pass, swap chain and synchronized presentation.
- [x] Local Nuklear D3D12 backend derived from the public-domain Nuklear sample.
- [x] Per-frame upload, constant, vertex, index and descriptor resources.
- [x] Wait only when a frame's allocator/resources are reused.
- [ ] Vulkan Win32 surface/swap chain, command buffers and synchronization.
- [ ] Vulkan texture/font upload and Nuklear draw-command renderer.
- [ ] Device-lost recovery and backend parity checks.
- [ ] GPU selection and diagnostics for hybrid-GPU systems.

## Price checker and market data
- [x] Initial plain-text item parser and normalized item model.
- [x] Application intents for item check, local search, history and settings.
- [x] Market domain models for league catalogs, league identity and persisted active league ID.
- [x] League-scoped cache-key construction.
- [x] League catalog refresh lifecycle with stale-catalog retention and forced refresh support.
- [x] Live poe.ninja economy-league HTTP provider, background refresh, selector UI and saved-ID persistence.
- [x] Item query model with category, league, currency, item-level and explicit/implicit/enchant/rune/pseudo stat ranges.
- [x] Query validation and stable query fingerprint.
- [ ] Versioned item/stat catalog with live definitions and tier metadata.
- [ ] Item query builder with property filters and editable min/max roll ranges.
- [x] Trade search service contract, league-aware query cache and configurable request throttling.
- [x] Manual handoff to the official Trade website for the selected league (user-driven search only).
- [ ] Supported live market overview provider for poe.ninja economy categories.
- [ ] Live individual-listing provider (only if GGG documents and permits a public API); do not use undocumented trade endpoints.
- [ ] Remote item search with league, category, rarity and stat filters.
- [ ] Price result model with listing age, currency, sample count and source presentation.
- [ ] poe.ninja economy overview provider for aggregate market data, sparkline history and exchange rates.
- [x] Separate versioned market observation file; ingestion and analytics read pipeline still pending.
- [x] Pure analytics calculations for median, quartiles, range, sample/listing counts and period-over-period change; mixed league/query/currency cohorts are rejected.
- [ ] Outlier policy and hourly/daily aggregation pipeline.
- [ ] Price trend chart with stale-data and low-confidence indicators.
- [ ] Item editor for quality, catalysts and socketables.
- [ ] Specialized flows for rare, unique, currency, gem, map/waystone and other item categories.
- [ ] Localization (RU/EN).
- [ ] Diagnostics and packaging.

## Known functional boundaries
- Item Search searches persisted local Recent Checks; it is not a remote trade search. PoE 2 arbitrary-item Trade API endpoints are not used because they are undocumented.
- Recent Checks persist locally and are limited to the last 32 parsed items.
- Price Check parses and records an item, selects a live economy league and can open the official Trade site; it does not yet fetch or display market prices.
- Language preference is persisted, but translated resource tables are not implemented.
- Vulkan is not a presentation backend yet; the application currently runs on DX12.


## Market analytics constraints
- A price-check result is a snapshot of current listings, not a historical time series.
- Historical prices for arbitrary rare items cannot be reconstructed retroactively from current listings. Firefog must collect and timestamp its own comparable search observations.
- Aggregate sources such as poe.ninja may provide historical series for supported economy categories (including unique-item data), but coverage and granularity vary by category and league.
- Every chart must expose the observation window, sample count, currency, league and data source. Never imply confidence from a tiny sample.
- Keep live listing retrieval and historical aggregate data behind separate provider interfaces. Treat undocumented endpoints as replaceable adapters, not stable contracts.
- League changes must scope queries, caches, observations and charts; never merge prices across leagues silently.
