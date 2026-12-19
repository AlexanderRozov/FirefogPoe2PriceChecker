# UI design

## Visual direction

Use Exiled Exchange 2 as a visual reference only. Do not copy its source code, artwork, icons or other assets. Keep the interface compact and information-dense, with restrained borders, layered dark surfaces and a warm amber primary action.

## Palette

| Role | Color |
| --- | --- |
| Window | #17191D |
| Panel | #202329 |
| Raised panel | #282D34 |
| Input | #121418 |
| Border | #383E47 |
| Primary text | #E5E7EB |
| Secondary text | #A1A7B0 |
| Muted text | #737B86 |
| Accent | #C99A45 |
| Accent hover | #D9AD5C |
| Success | #79A879 |
| Warning | #D5A34F |
| Error | #C96A64 |

Typography: the current Nuklear built-in font at its default size. A bundled or system Segoe UI font can be added in a later typography pass.

## Price Check

The first screen contains a title, short description, multiline item-description field, Check Price primary action, Paste and Clear secondary actions, a status line and a result area.

The current implementation uses Nuklear with the D3D12 sample renderer backend. It supports multiline UTF-8 text entry, Ctrl+C/Ctrl+X/Ctrl+V through Win32 clipboard callbacks, a Paste button, clearing, empty/whitespace validation and explicit placeholder states. The market provider is not connected; the UI must never display a fabricated estimate.

## Interaction states

Buttons must distinguish normal, hover, pressed, focused and disabled states. The primary action uses the amber accent; secondary actions use raised dark surfaces and subtle borders. Destructive actions should use a restrained red treatment when introduced.

## Planned screens

- Item Search: search field, category filters and compact result rows.
- Recent Checks: item, check time and last known price, with confirmation before clearing history.
- Settings: language, renderer selection, theme, cache and diagnostics.

## UI implementation direction

The shared Nuklear view is now separate from Win32 and graphics APIs. The D3D12 adapter consumes its draw commands; the same view API is intended for the future Vulkan adapter. Do not let UI code depend on D3D12 or Vulkan types.
