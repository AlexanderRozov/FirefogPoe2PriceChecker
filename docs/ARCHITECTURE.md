# Architecture

Windows 10/11 x64, C17. CMake is the sole build system; Visual Studio and CLion are IDE frontends.

## Layers
- Core: domain model, configuration, parsing and localization. No dependency on Win32 or graphics APIs.
- Application: use cases and orchestration.
- Platform/Win32: window lifecycle and OS integration.
- UI: shared Nuklear widgets (planned).
- Renderer: backend-neutral API with DX12 and Vulkan implementations.

## Renderer contract
The application asks the renderer abstraction to initialize the configured backend and present frames. The initial configuration uses AUTO, which currently selects the implemented DX12 backend. The Vulkan module is only an API/device bootstrap at this stage and is intentionally not selected by the application until its Win32 surface, swap chain and presentation path exist.

The DX12 implementation currently owns:
- D3D12 device and direct command queue.
- Two command allocators and a graphics command list.
- DXGI flip-discard swap chain with two back buffers.
- RTV descriptor heap and render-target views.
- Per-frame fence values and a fence event to protect allocator reuse.
- Back-buffer resize and orderly GPU synchronization during shutdown.

The current frame renders a simple clear pass. Nuklear integration, descriptor management for UI textures/fonts, device-removed recovery and user-facing backend settings are still pending. Backend changes will be applied by recreating the renderer at application startup.

## Platform and compliance boundaries
No game-process memory access, injection, hooks or automated gameplay. OS integrations such as clipboard, log parsing, global hotkeys, overlays and capture/OCR must be reviewed separately against current GGG policies before implementation.
