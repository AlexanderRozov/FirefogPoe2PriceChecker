# Architecture

Windows 10/11 x64, C17. CMake is the sole build system; Visual Studio and CLion are IDE frontends.

## Layers

- Core: domain model, configuration, parsing and localization. No dependency on Win32 or graphics APIs.
- Application: use cases and orchestration.
- Platform/Win32: window lifecycle, message dispatch and operating-system integration.
- UI: renderer-independent Nuklear view state, page layout and user interaction. It has no dependency on Win32 or graphics APIs.
- Renderer: backend-neutral API with DX12 and Vulkan implementations.

The UI must not call renderer APIs, game APIs or trade endpoints directly. UI actions should be translated into application intents as the application layer is introduced. Platform-specific input and window events stay in the Win32 adapter. The public renderer header forward-declares the window type; the renderer implementation consumes the Win32 definition privately. The renderer target therefore does not expose or link the platform target as part of its public contract.

## Renderer contract

The application asks the renderer abstraction to initialize the configured backend and present frames. The initial configuration uses AUTO, which currently selects the implemented DX12 backend. The Vulkan module is only an API/device bootstrap at this stage and is intentionally not selected by the application until its Win32 surface, swap chain and presentation path exist.

The DX12 implementation owns:

- D3D12 device and direct command queue.
- Two command allocators and a graphics command list.
- DXGI flip-discard swap chain with two back buffers.
- RTV descriptor heap and render-target views.
- Per-frame fence values and a fence event to protect allocator reuse.
- Back-buffer resize and orderly GPU synchronization during shutdown.

The DX12 frame now renders the shared Nuklear draw list. The UI view owns only Nuklear state and page data; it does not issue graphics API calls. The D3D12 adapter owns Nuklear's D3D12 upload/render backend and translates Win32 events into Nuklear input. The upstream sample backend currently uses global renderer state and a shared upload buffer, so the application intentionally supports one active D3D12 renderer instance and serializes GPU frames until a per-frame upload implementation replaces it. Backend changes will be applied by recreating the renderer at application startup.

## Price-check view

The initial Price Check view provides:

- Multiline item-description input.
- Clipboard Paste and input Clear actions.
- Check Price action with explicit empty-input handling.
- Status and estimate placeholders that do not fabricate a price while no pricing provider is connected.

The current Check Price action is deliberately a UI stub. It rejects empty and whitespace-only input, but does not call the Path of Exile trade API and does not claim to estimate an item's value. Item text is stored in an 8,192-byte UTF-8 buffer (up to 8,191 bytes plus the terminator).

## Platform and compliance boundaries

No game-process memory access, injection, hooks or automated gameplay. OS integrations such as clipboard, log parsing, global hotkeys, overlays and capture/OCR must be reviewed separately against current GGG policies before implementation.
