# Market data and price analytics

## Current implementation status

The first market-domain slice is now present in `src/market/market.h` and
`src/market/market.c`:

- League catalog validation and lookup, plus league-prefixed cache keys.
- A normalized item-query model with stat groups and min/max roll constraints.
- Query validation and a deterministic fingerprint for cache/storage identity.
- Median, quartile, observed-range, listing-count and period-change calculations.
- Analytics rejects mixed league, query-fingerprint or currency cohorts.

The persisted active league ID is stored separately in application settings. A
Windows WinHTTP provider now loads the active PoE 2 economy leagues from poe.ninja's
documented public `/poe2/api/economy/leagues` endpoint. The request runs on a worker
thread, the UI receives the result on the main thread, and the Price Check header
allows selecting and refreshing the catalog. Failed refreshes keep the saved league
selection. The provider uses a bounded response size and short network timeouts.

The market snapshot file and the query/trade service abstractions exist, but they
are not yet connected to a real economy overview fetch or to the Price Check results
surface. Arbitrary item-level Trade Search is intentionally not implemented through
undocumented `/api/trade2/*` endpoints. The supported next provider is poe.ninja's
documented economy overview API, which covers aggregate currency and supported
unique-item categories rather than arbitrary rare-item listings. Trade website
searches remain user-driven and open externally.

## Goals

Build a useful PoE 2 market companion without conflating current asking prices, aggregate economy estimates and historical observations. The UI must always identify the league, currency, source, observation time and sample size.

## Core concepts

- League: stable provider ID/slug, display name, realm, category (temporary/permanent, hardcore/softcore, solo-self-found where supported), active/ended state and provider refresh time.
- Item query: normalized item category and properties plus selected stat filters. It is not the same thing as the parsed clipboard item.
- Listing snapshot: a point-in-time response from a live search. Store fetched time, listing time when available, league ID, query fingerprint, currency, price, item properties and source.
- Market observation: a normalized aggregate point used for trend analytics. It may be derived from a provider's historical series or from repeated Firefog listing snapshots.
- Price series: ordered observations for one league, category/item identity, query fingerprint and currency normalization policy.

## Provider boundaries

Keep providers independent and replaceable:

1. LeagueCatalogProvider supplies league metadata. Persist the selected provider ID, not the display label. Refresh the catalog without changing the user's selection unless that league is no longer available.
2. TradeSearchProvider retrieves current listings for a normalized item query. It owns request serialization, rate limiting, retry/backoff, pagination and response validation. Keep undocumented/internal endpoints isolated behind this adapter and subject to a separate GGG policy review.
3. EconomyHistoryProvider supplies aggregate market series where available (for example, supported poe.ninja economy categories). It must not claim item-level coverage for categories the source does not expose.
4. CurrencyRateProvider converts values using timestamped exchange rates. Never normalize historical prices with today's exchange rate.

No UI component should know HTTP details or provider-specific JSON.

## Data collection and storage

Recent Checks remains a user-action history. Market observations need a separate store and retention policy.

A market snapshot should include at least:
- source/provider and source schema version;
- league ID and item/query fingerprint;
- fetched-at UTC timestamp and source timestamp when available;
- price amount and currency ID;
- listing count and sample metadata;
- normalized item properties/mod rolls needed to assess comparability.

For rare items, a query fingerprint alone is not enough to guarantee comparability. Retain the selected stat filters and ranges, item level, base type, sockets, quality and other relevant properties. If the query changes materially, start a separate series or explicitly mark the series as a different cohort.

Use a bounded local database for market observations (SQLite is the preferred candidate, subject to dependency review). Do not expand the fixed-size history.bin Recent Checks file into a market database.

## Analytics

For each bucket (hour/day, depending on source granularity), calculate:
- median asking price;
- lower/upper quantiles and observed range;
- sample/listing count;
- change against the previous comparable bucket;
- normalized currency and exchange-rate timestamp.

Filter obvious outliers conservatively and preserve raw observations for inspection. Show both raw listing distribution and aggregate trend where possible. Confidence is based on sample size, freshness, spread and query comparability; do not display a single unqualified estimated value.

## Important source limitation

Current Trade search results are not historical data. A historical chart for a rare-item query can only begin after Firefog starts collecting comparable snapshots (or if a source explicitly provides a historical series for that exact category). poe.ninja documents historical series for supported economy categories, including unique items, but this does not imply full coverage for arbitrary rare items.

The application must distinguish:
- Live listings — currently returned offers;
- Observed trend — Firefog's own snapshots over time;
- Provider history — an external aggregate series with its own coverage and methodology.

## UI flow

The Price Check page should have:
- a persistent league selector in the header;
- a compact item identity/property header;
- a left filter panel grouped into properties, explicit, implicit, crafted and pseudo stats;
- enabled stat rows with editable min/max values and tier hints;
- a listings table with price, item level/roll context, seller status when available and listing age;
- separate Listings and Price trend tabs;
- a trend summary with median, change %, time range, sample count and last update;
- explicit states for no data, stale data, rate limiting and low sample confidence.

Changing league invalidates the active search and scopes all subsequent listings, caches and price series to the newly selected league.

## Implementation order

1. Domain models and config: league, selected league ID, currency, item query and market result types.
2. Live league catalog provider and selector (initial integration implemented).
3. Versioned item/stat catalog and category-aware query construction.
4. Supported poe.ninja economy overview provider with caching and refresh limits.
5. Current aggregate economy results and manual official Trade website handoff.
6. Separate market snapshot store and ingestion of supported aggregate observations.
7. Aggregate economy provider and currency history.
8. Trend analytics and chart UI.
9. Item-specific snapshot history where comparable observations can be collected.
10. Specialized item editor and category-specific experiences.

Do not copy EE2 source code, artwork, icons or screenshots into Firefog. Use it only as a workflow and information-hierarchy reference.
