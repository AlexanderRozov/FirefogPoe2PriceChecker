cmake_minimum_required(VERSION 3.25)

project(FirefogPoe2PriceChecker C)

option(POE_RENDERER_D3D12 "Build the Direct3D 12 renderer" ON)
option(POE_RENDERER_VULKAN "Build the Vulkan capability probe" ON)
option(POE_BUILD_TESTS "Build unit tests" ON)

if(NOT WIN32)
    message(FATAL_ERROR "Windows is the current target platform.")
endif()

if(NOT POE_RENDERER_D3D12)
    message(FATAL_ERROR
        "The application requires the Direct3D 12 presentation backend. "
        "Vulkan presentation is not implemented yet.")
endif()

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

if(MSVC)
    add_compile_options(/W4)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

set(POE_WINDOWS_DEFINITIONS
    UNICODE
    _UNICODE
    WIN32_LEAN_AND_MEAN
    NOMINMAX
    WINVER=0x0A00
    _WIN32_WINNT=0x0A00
)

add_library(poe_core STATIC
    src/core/config.c
)
target_include_directories(poe_core PUBLIC src)

add_library(poe_ui STATIC
    src/ui/price_check_view.c
)
target_include_directories(poe_ui PUBLIC src)
target_compile_definitions(poe_ui PRIVATE ${POE_WINDOWS_DEFINITIONS})
target_link_libraries(poe_ui PUBLIC user32 gdi32)

add_library(poe_platform STATIC
    src/platform/windows/window.c
)
target_include_directories(poe_platform PUBLIC src)
target_compile_definitions(poe_platform PRIVATE ${POE_WINDOWS_DEFINITIONS})
target_link_libraries(poe_platform PUBLIC poe_ui user32 gdi32)

add_library(poe_renderer STATIC
    src/renderer/renderer.c
)
target_include_directories(poe_renderer PUBLIC src)
target_compile_definitions(poe_renderer PRIVATE ${POE_WINDOWS_DEFINITIONS})
target_link_libraries(poe_renderer PUBLIC poe_platform)

if(POE_RENDERER_D3D12)
    add_library(poe_d3d12 STATIC
        src/renderer/d3d12/d3d12.c
    )
    target_include_directories(poe_d3d12 PUBLIC src)
    target_compile_definitions(poe_d3d12 PRIVATE ${POE_WINDOWS_DEFINITIONS})
    target_link_libraries(poe_d3d12 PUBLIC d3d12 dxgi dxguid)

    target_compile_definitions(poe_renderer PRIVATE POE_HAS_D3D12=1)
    target_link_libraries(poe_renderer PUBLIC poe_d3d12)
endif()

if(POE_RENDERER_VULKAN)
    find_package(Vulkan QUIET)

    if(Vulkan_FOUND)
        add_library(poe_vulkan STATIC
            src/renderer/vulkan/vulkan.c
        )
        target_include_directories(poe_vulkan PUBLIC src)
        target_link_libraries(poe_vulkan PUBLIC Vulkan::Vulkan)
    else()
        message(WARNING "Vulkan SDK not found; Vulkan capability probe omitted.")
    endif()
endif()

add_executable(poe_price_checker WIN32
    src/app/main.c
)
target_compile_definitions(poe_price_checker PRIVATE ${POE_WINDOWS_DEFINITIONS})
target_link_libraries(poe_price_checker PRIVATE
    poe_core
    poe_platform
    poe_renderer
)

if(POE_BUILD_TESTS)
    enable_testing()

    add_executable(poe_core_tests
        tests/config_tests.c
    )
    target_link_libraries(poe_core_tests PRIVATE poe_core)

    add_test(NAME poe_core_tests COMMAND poe_core_tests)
endif()
