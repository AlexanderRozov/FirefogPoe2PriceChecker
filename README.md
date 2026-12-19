# FirefogPoe2PriceChecker

A lightweight native Windows companion application for Path of Exile 2.

## Technology

- C17 and CMake (Visual Studio / CLion)
- Win32 platform layer with per-monitor-v2 DPI awareness
- Direct3D 12 renderer with per-frame UI buffers
- Native layered Win32/GDI overlay window
- Vulkan API bootstrap (presentation path is not implemented)
- Nuklear v4.13.4 shared immediate-mode UI
- Core item model and Application intent dispatch

## Build

See [docs/BUILD.md](docs/BUILD.md) for prerequisites and commands.

CMake options:
- \`POE_RENDERER_D3D12\`
- \`POE_RENDERER_VULKAN\`
- \`POE_BUILD_TESTS\`

## Current functionality

- **Price Check:** paste or type copied item text, parse its name/base/rarity/item level, and add it to Recent Checks.
- **Item Search:** filter saved checks by item text and rarity.
- **Recent Checks:** reopen an item or clear history. The last 32 parsed items persist across sessions.
- **Settings:** dedicated General, Appearance, Window, Overlay, Hotkeys, Data and Diagnostics sections. General, Appearance and Window expose persisted settings; Data exposes local history behavior. Overlay settings control a separate layered Win32/GDI panel: position, opacity, click-through and visibility of item information, price-check status and notifications. Hotkeys support editable global combinations, duplicate detection and Win32 registration with OS-conflict reporting. Settings persist in `%APPDATA%\\Firefog\\Poe2PriceChecker\\settings.ini`.
- **System tray:** the application keeps a notification-area icon with Open, Settings, Open config folder and Exit commands. Closing or minimizing the window hides it to the tray by default; Exit is available from the tray menu.
- **Input:** clipboard integration, Ctrl+1..4 page shortcuts and Nuklear Tab focus navigation. Global shortcuts default to Ctrl+Shift+P (show/hide application), Ctrl+Shift+S (Settings) and Ctrl+Shift+O (show/hide overlay); all can be rebound in Settings.
- **Display:** per-monitor-v2 DPI awareness and oversampled Segoe UI font atlas sizes matched to effective DPI and user scale.

## Current limitations

No trade/catalog provider is connected. Item Search is local-history search only, and Price Check does not return market prices. League selection, remote item filters, price results and price analytics are not implemented yet. Language preference is stored, but translated resources are not implemented. Vulkan presentation is not implemented; DX12 is the active backend. See [docs/ROADMAP.md](docs/ROADMAP.md).

## Compliance

The project must remain an external companion utility: no game-process memory access, DLL injection, hooks or automated gameplay/trade actions. See [docs/GGG_COMPLIANCE.md](docs/GGG_COMPLIANCE.md).
