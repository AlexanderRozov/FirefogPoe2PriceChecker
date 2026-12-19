# Roadmap

## Foundation
- [x] C17/CMake base and IDE presets.
- [x] Win32 window shell and message dispatch.
- [x] Backend abstraction and initial DX12/Vulkan API bootstrap.
- [x] DX12 device, direct command queue, command allocators and command list.
- [x] DX12 flip-model swap chain, RTVs, frame fences and present loop.
- [x] DX12 resize handling and orderly GPU wait during shutdown.
- [x] Define typed language settings and validate application configuration.\n- [ ] Persist settings and expose backend selector.

## User interface
- [x] Initial Price Check screen with multiline item input.
- [x] Clipboard Paste and input Clear actions.
- [x] Check Price empty/whitespace-input validation and honest placeholder result state.\n- [x] Enforce an item-input length limit and minimum usable window dimensions.
- [x] Initial dark palette and custom amber/secondary button rendering.
- [ ] Replace temporary Win32 controls with shared Nuklear widgets.
- [ ] Add reusable panels, text fields, tabs, tooltips and keyboard navigation.
- [ ] Add Recent Checks, Item Search and Settings screens.
- [ ] Connect UI actions to application intents and view models.

## Rendering
- [x] DX12 clear pass and synchronized presentation.
- [ ] DX12 texture/font upload and Nuklear draw-command renderer.
- [ ] Vulkan Win32 surface/swap chain, command buffers and synchronization.
- [ ] Vulkan texture/font upload and Nuklear draw-command renderer.
- [ ] Device-lost recovery and backend parity tests.
- [ ] GPU selection and diagnostics for hybrid-GPU systems.

## Price checker
- [ ] Item parser and normalized item model.
- [ ] Trade API client, throttling and cache.
- [ ] Price result model, confidence and source presentation.
- [ ] RU/EN localization.
- [ ] Settings, diagnostics and packaging.
