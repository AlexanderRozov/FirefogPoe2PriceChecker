# Build

## Requirements

- Windows 10/11 x64.
- CMake 4.2+ (the Visual Studio 2026 generator requires CMake 4.2).
- Visual Studio 2026 with the Desktop development with C++ workload, or CLion with an MSVC toolchain.
- Windows 10/11 SDK.
- Ninja for the vcpkg/Ninja preset.
- Vulkan SDK is optional; DX12 is the active renderer implementation.
- Git is required by CMake FetchContent to retrieve Nuklear v4.13.4 on the first configure.

## Ninja Multi-Config + vcpkg

Set \`VCPKG_ROOT\` to your vcpkg checkout, then run:

    cmake --preset windows-vcpkg
    cmake --build --preset debug
    ctest --preset debug-tests

Release:

    cmake --build --preset release

## Visual Studio 2026 generator

    cmake --preset windows-vs2026
    cmake --build --preset vs-debug
    ctest --preset vs-debug-tests

Open the repository folder in Visual Studio 2026 or CLion and select the matching CMake configure preset. The project does not maintain a separate solution or IDE-specific build definition.

The first CMake configure downloads Nuklear v4.13.4 into the build's FetchContent directory. Subsequent configures reuse the cached checkout. An internet connection and Git are required for the initial configure. The application owns a local D3D12 Nuklear backend based on the public-domain upstream sample; shader bytecode headers are included from the fetched Nuklear checkout. Its upload, constant, vertex, index and descriptor resources are duplicated per swap-chain frame.

## Renderer options

- \`POE_RENDERER_D3D12=ON|OFF\`
- \`POE_RENDERER_VULKAN=ON|OFF\`
- \`POE_BUILD_TESTS=ON|OFF\`

Vulkan is currently only an API/device bootstrap and is not selectable by the application yet. DX12 must remain enabled because it is the only backend with a working swap-chain presentation path. Setting \`POE_RENDERER_D3D12=OFF\` is rejected by CMake until Vulkan presentation is implemented.

## Local data

Application settings and the last 32 parsed item checks are stored under:

    %APPDATA%\Firefog\Poe2PriceChecker\

The settings file is \`settings.ini\`; recent item text is stored in a versioned \`history.bin\` file. The history file is replaced through a temporary file after a successful flush.
