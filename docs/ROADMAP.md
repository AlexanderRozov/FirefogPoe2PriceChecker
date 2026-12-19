# Roadmap

## Foundation
- [x] C17/CMake base and IDE presets.
- [x] Win32 window shell.
- [x] Backend abstraction and initial DX12/Vulkan API bootstrap.
- [x] DX12 device, direct command queue, command allocators and command list.
- [x] DX12 flip-model swap chain, RTVs, frame fences and present loop.
- [x] DX12 resize handling and orderly GPU wait during shutdown.
- [ ] Persist settings and expose backend selector.
- [ ] Integrate Nuklear shared UI.

## Rendering
- [x] DX12 clear pass and synchronized presentation.
- [ ] DX12 texture/font upload and Nuklear draw-command renderer.
- [ ] Vulkan Win32 surface/swap chain, command buffers and synchronization.
- [ ] Vulkan texture/font upload and Nuklear draw-command renderer.
- [ ] Device-lost recovery and backend parity tests.
- [ ] GPU selection and diagnostics for hybrid-GPU systems.

## Price checker
- [ ] Item input workflow, reviewed against current GGG rules.
- [ ] Item parser and normalized item model.
- [ ] Trade API client, throttling and cache.
- [ ] RU/EN localization.
- [ ] Settings, diagnostics and packaging.
