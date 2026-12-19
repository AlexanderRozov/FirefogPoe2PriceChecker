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

Typography: Segoe UI, 13–14 px body text, 12 px secondary text and 16–18 px section headings.

## Price Check

The first screen contains a title, short description, multiline item-description field, Check Price primary action, Paste and Clear secondary actions, a status line and a result area.

The current implementation is a native Win32 shell. It supports text entry, clipboard paste, clearing, empty-input validation and explicit placeholder states. The market provider is not connected; the UI must never display a fabricated estimate.

## Interaction states

Buttons must distinguish normal, hover, pressed, focused and disabled states. The primary action uses the amber accent; secondary actions use raised dark surfaces and subtle borders. Destructive actions should use a restrained red treatment when introduced.

## Planned screens

- Item Search: search field, category filters and compact result rows.
- Recent Checks: item, check time and last known price, with confirmation before clearing history.
- Settings: language, renderer selection, theme, cache and diagnostics.

## UI implementation direction

The current native controls are an initial functional shell, not the final cross-renderer UI. The planned implementation is Nuklear with a shared widget layer and backend-specific draw-command rendering. Do not let UI code depend on D3D12 or Vulkan types.
