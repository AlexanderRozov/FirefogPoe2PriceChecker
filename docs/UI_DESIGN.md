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

Typography uses Windows Segoe UI at effective-DPI font sizes from 12 to 72 px. If the system font file is unavailable, the built-in Nuklear font is used. Layout metrics, padding and spacing follow monitor DPI and the user scale multiplier.

## Pages

- Price Check: multiline copied-item text, Check Item, Paste and Clear actions, parsed item preview and explicit market-provider status.
- Item Search: text query, rarity filter and result rows from persisted local checks. A future trade/catalog provider will extend this page without coupling UI to HTTP.
- Recent Checks: persisted item/base/rarity summaries, reopen action and clear-history action with confirmation.
- Settings uses dedicated General, Appearance, Window, Overlay, Hotkeys, Data and Diagnostics sections. General, Appearance and Window are backed by persisted settings. Data exposes local history behavior. Hotkeys provide editable global bindings with modifier capture, duplicate validation and Win32 RegisterHotKey registration. Overlay position, opacity, click-through and element visibility preferences are persisted; the overlay surface and renderer remain under development. Diagnostics currently displays basic renderer/configuration context; persistent logging and an in-app error viewer remain future work. The tray menu exposes Open, Settings, Open config folder and Exit. Renderer selection remains unavailable until Vulkan presentation is implemented.

## Interaction

Ctrl+1..4 switches the main pages. Global Ctrl+Shift+P toggles the main window, Ctrl+Shift+S opens Settings and Ctrl+Shift+O toggles the overlay by default; all three can be rebound. Global Ctrl+Shift+P toggles the application window and Ctrl+Shift+S opens Settings by default; both bindings can be changed. The Settings page has its own seven-section navigation. The notification-area icon remains available while the main window is hidden; its context menu provides Open, Settings and Exit. Clicking the window close button hides it to the tray by default, while Exit explicitly terminates the process.  Nuklear's Tab navigation moves focus through controls. Ctrl+C/Ctrl+X/Ctrl+V use the Win32 Unicode clipboard adapter. The primary action uses amber; secondary actions use raised surfaces. Keep status text explicit and never present an estimate without a real market response.

## Implementation

The shared Nuklear view depends on Application intents and domain models, not on Win32 or D3D12. The local D3D12 adapter converts Nuklear draw commands using per-frame upload, constant, vertex, index and descriptor resources. The same UI contract is intended for a future Vulkan adapter.
