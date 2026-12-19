# Roadmap

## Foundation
- [x] C17/CMake base and IDE presets.
- [x] Win32 window shell and message dispatch.
- [x] Backend abstraction and initial DX12/Vulkan API bootstrap.
- [x] DX12 device, direct command queue, command allocators and command list.
- [x] DX12 flip-model swap chain, RTVs, frame fences and present loop.
- [x] DX12 resize handling and orderly GPU wait during shutdown.
- [x] Define typed language settings and validate application configuration.
- [ ] Persist settings and expose backend selector.

## User interface
- [x] Initial Price Check screen with multiline item input.
- [x] Clipboard Paste and input Clear actions.
- [x] Check Price empty/whitespace-input validation and honest placeholder result state.
- [x] Enforce an item-input length limit and minimum usable window dimensions.
- [x] Initial dark palette and custom amber/secondary button rendering.
- [x] Replace temporary Win32 controls with shared Nuklear widgets and D3D12 draw submission.
- [x] Connect Win32 keyboard, mouse and Unicode clipboard input to Nuklear.
- [x] Add initial reusable page navigation and multiline item editor.
- [ ] Add tooltips and complete keyboard navigation.
- [x] Add initial navigation placeholders for Item Search, Recent Checks and Settings.
- [ ] Implement Item Search, Recent Checks and Settings content.
- [ ] Connect UI actions to application intents and view models.

## Rendering
- [x] DX12 clear pass and synchronized presentation.
- [x] DX12 font atlas upload and Nuklear draw-command renderer.
- [x] Serialize Nuklear backend submissions to protect its shared upload buffer.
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
