# Architecture

Windows 10/11 x64, C17. CMake is the sole build system; Visual Studio and CLion are IDE frontends.

## Layers

- Core: typed configuration, normalized item model and plain-text item parsing. No Win32, UI or graphics dependencies.
- Application: intent dispatch, item-check orchestration, local search over recent checks and bounded in-memory history.
- Platform/Win32: window lifecycle, per-monitor DPI awareness, message dispatch, clipboard and persistent settings storage.
- UI: renderer-independent Nuklear view state, page layout, theme and interaction. It depends on Application contracts, never on Win32 or graphics APIs.
- Renderer: backend-neutral API with the active DX12 implementation and an incomplete Vulkan bootstrap.

UI actions are expressed as \`PoeApplicationIntent\` values and dispatched by the Application layer. The public renderer header forward-declares platform and application types; the private renderer composition layer wires the UI, window events and clipboard adapter.

## Application and domain model

\`PoeItem\` stores the original UTF-8 item text plus parsed name, base type, rarity and item level. The parser skips common metadata lines and does not infer market values. \`PoeApplicationState\` owns the current configuration and up to 32 recent checks. Supported intents currently cover parsing/checking an item, searching the local recent-check list, reopening a recent item, clearing history and updating settings.

The current search is intentionally local to the recorded history. No official trade/catalog provider is connected yet, so a search must not imply that it queried the live market. Recent checks currently live in memory for the current process; persistent history is a later storage milestone.

## Settings

Settings are stored under \`%APPDATA%\\Firefog\\Poe2PriceChecker\\settings.ini\`. The persisted values are renderer preference, language, theme and user UI scale. The current runtime uses Direct3D 12; an unavailable persisted Vulkan preference safely falls back to AUTO/DX12. UI scale is multiplied by the active monitor DPI scale.

## Renderer contract

The application asks the renderer abstraction to initialize the configured backend and present frames. AUTO currently selects DX12. The Vulkan module remains an API/device bootstrap and is not selectable until Win32 surface, swap-chain and presentation support exists.

The DX12 implementation owns the device, direct queue, flip-discard swap chain, RTVs, command allocators, command list and fence synchronization. The Nuklear backend is now a local implementation based on the public-domain Nuklear D3D12 sample. It keeps shared pipeline/font/context state but allocates independent upload, constant, vertex, index and shader-visible descriptor resources for each swap-chain frame. A frame waits only when its own allocator and UI buffers are about to be reused; it no longer serializes every present.

## UI and input

The shared UI contains Price Check, Item Search, Recent Checks and Settings pages. It supports clipboard paste, multiline UTF-8 editing, Ctrl+1..4 page shortcuts, Nuklear Tab focus navigation, dark/light themes, language selection and a user scale multiplier. The Win32 window is per-monitor-v2 DPI aware; Segoe UI font sizes and layout metrics follow DPI.

Price Check parses and records the copied item. The market provider is not connected, so the application reports that limitation instead of fabricating an estimate. Item Search filters the local history by text and rarity. Recent Checks can reopen an item or clear the session history.

## Platform and compliance boundaries

No game-process memory access, injection, hooks or automated gameplay/trade. OS integrations such as clipboard, log parsing, global hotkeys, overlays and capture/OCR must be reviewed separately against current GGG policies before implementation.
