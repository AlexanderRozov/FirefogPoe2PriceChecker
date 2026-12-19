# FirefogPoe2PriceChecker

A lightweight native Windows companion application for Path of Exile 2.

## Technology

- C17
- CMake presets for Visual Studio and CLion
- Win32 platform layer
- Direct3D 12 rendering backend (active implementation)
- Vulkan backend bootstrap (presentation path is not implemented yet)
- Nuklear v4.13.4 shared immediate-mode UI

## Build

See [docs/BUILD.md](docs/BUILD.md) for prerequisites and commands.

Backends can be enabled or disabled at configure time:
- `POE_RENDERER_D3D12`
- `POE_RENDERER_VULKAN`

## Current status

The application creates a Win32 window and a Direct3D 12 device, command queue, two-buffer flip-model swap chain, RTVs, command allocators, command list and fence. It clears and presents frames, handles window resizing, and waits for GPU work during shutdown.

The current UI is rendered through Nuklear's D3D12 backend and includes the Price Check editor plus navigation placeholders for Item Search, Recent Checks and Settings. Persisted backend settings, the Vulkan Win32 surface/swap chain, item parsing and trade lookup remain future milestones. See [docs/ROADMAP.md](docs/ROADMAP.md).

## Compliance

The project must remain an external companion utility: no game-process memory access, DLL injection, hooks or automated gameplay/trade actions. See [docs/GGG_COMPLIANCE.md](docs/GGG_COMPLIANCE.md).
