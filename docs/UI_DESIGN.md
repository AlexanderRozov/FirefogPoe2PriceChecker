# UI design

## Visual direction

Use Exiled Exchange 2 as a visual reference only. Do not copy its source code, artwork, icons or other assets. Keep the interface compact and information-dense, with restrained borders, layered surfaces and a warm amber primary action.

## Palette

| Role | Dark | Light |
| --- | --- | --- |
| Window | #17191D | #F5F6F8 |
| Panel | #202329 | #E8EBEF |
| Raised panel | #282D34 | #DCE0E6 |
| Input | #121418 | #FFFFFF |
| Border | #383E47 | #C3C9D1 |
| Primary text | #E5E7EB | #22262C |
| Secondary text | #A1A7B0 | #535B66 |
| Muted text | #737B86 | #707882 |
| Accent | #C99A45 | #C99A45 |
| Accent hover | #D9AD5C | #D9AD5C |

Typography prefers Windows Segoe UI Variable when installed, falls back to classic Segoe UI, and uses an oversampled Nuklear atlas. The atlas contains integer pixel sizes from 12 to 36 px; the renderer selects the closest effective size for the current monitor DPI and user scale instead of stretching a small set of widely spaced bitmaps. Horizontal/vertical oversampling is enabled and pixel snapping is disabled for smoother glyph edges. If the system font file is unavailable, the built-in Nuklear font is used.

HarfBuzz is a text-shaping engine, not a font or rasterizer. It cannot simply be linked into the current Nuklear path: Nuklear's font callback maps Unicode codepoints to atlas glyphs, while HarfBuzz produces positioned glyph IDs. Proper HarfBuzz support therefore requires a glyph-ID atlas/cache and a shaped-text rendering path. Keep this as a deliberate renderer milestone rather than adding an unused dependency. On Windows, DirectWrite is also a viable native shaping/rasterization backend to evaluate.

## Pages

- Price Check: multiline copied-item text, Check Item, Paste and Clear actions, parsed item preview and explicit market-provider status.
- Item Search: text query, rarity filter and result rows from persisted local checks. A future trade/catalog provider will extend this page without coupling UI to HTTP.
- Recent Checks: persisted item/base/rarity summaries, reopen action and clear-history action with confirmation.
- Settings uses dedicated General, Appearance, Window, Overlay, Hotkeys, Data and Diagnostics sections. General, Appearance and Window are backed by persisted settings. Data exposes local history behavior. Hotkeys provide editable global bindings with modifier capture, duplicate validation and Win32 RegisterHotKey registration. Overlay uses a separate layered Win32/GDI window. Its position, opacity, click-through mode and visibility of item information, price-check status and notifications are persisted and applied at runtime. Diagnostics currently displays basic renderer/configuration context; persistent logging and an in-app error viewer remain future work. The tray menu exposes Open, Settings, Open config folder and Exit. Renderer selection remains unavailable until Vulkan presentation is implemented.

## Interaction

Ctrl+1..4 switches the main pages. Global Ctrl+Shift+P toggles the main window, Ctrl+Shift+S opens Settings and Ctrl+Shift+O toggles the overlay by default; all three can be rebound. The Settings page has its own seven-section navigation. The notification-area icon remains available while the main window is hidden; its context menu provides Open, Settings and Exit. Clicking the window close button hides it to the tray by default, while Exit explicitly terminates the process.  Nuklear's Tab navigation moves focus through controls. Ctrl+C/Ctrl+X/Ctrl+V use the Win32 Unicode clipboard adapter. The primary action uses amber; secondary actions use raised surfaces. Keep status text explicit and never present an estimate without a real market response.

## Implementation

The shared Nuklear view depends on Application intents and domain models, not on Win32 or D3D12. The local D3D12 adapter converts Nuklear draw commands using per-frame upload, constant, vertex, index and descriptor resources. The same UI contract is intended for a future Vulkan adapter.


## Price-check layout direction

The EE2 RareCheck reference screenshot in its repository uses a compact vertical flow: league at the top, item category/properties, selectable explicit and pseudo-stat rows with roll inputs, then matched listing count and a dense listing table. Its strongest interaction choice is that the player explicitly selects which stats matter; the tool does not pretend to infer the item's value automatically.

Firefog should preserve that fast workflow but use a calmer native layout:

- A persistent top bar with league selector, item identity and refresh state.
- A filter column with grouped properties, explicit/implicit/pseudo sections, enabled checkboxes, tier hints and editable min/max roll values.
- A results area with a compact summary (median, range, sample count and last update) above sortable listings.
- Separate Listings and Price trend views so live asking prices are not confused with historical aggregates.
- Clear empty, loading, rate-limited and stale-data states; never show fabricated prices.
- Use restrained card surfaces, consistent 8/12/16 px spacing, stronger hierarchy and a readable font size rather than reproducing the game's ornate frame.

Do not copy EE2 screenshots, game artwork, icons or other assets. They are reference material for information hierarchy only.
