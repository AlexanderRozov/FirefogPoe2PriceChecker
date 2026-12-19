cmake_minimum_required(VERSION 3.25)

project(FirefogPoe2PriceChecker C)

include(FetchContent)

option(POE_RENDERER_D3D12 "Build the Direct3D 12 renderer" ON)
option(POE_RENDERER_VULKAN "Build the Vulkan capability probe" ON)
option(POE_BUILD_TESTS "Build unit tests" ON)

if(NOT WIN32)
    message(FATAL_ERROR "Windows is the current target platform.")
endif()
if(NOT POE_RENDERER_D3D12)
    message(FATAL_ERROR "The application requires the Direct3D 12 presentation backend.")
endif()

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
if(MSVC)
    add_compile_options(/W4 /permissive- /utf-8)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

set(POE_WINDOWS_DEFINITIONS UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX WINVER=0x0A00 _WIN32_WINNT=0x0A00)

FetchContent_Declare(nuklear
    GIT_REPOSITORY https://github.com/Immediate-Mode-UI/Nuklear.git
    GIT_TAG v4.13.4
    GIT_SHALLOW TRUE
)
FetchContent_GetProperties(nuklear)
if(NOT nuklear_POPULATED)
    FetchContent_Populate(nuklear)
endif()

add_library(nuklear STATIC src/ui/nuklear_impl.c)
target_include_directories(nuklear SYSTEM PUBLIC ${nuklear_SOURCE_DIR})
target_compile_definitions(nuklear PUBLIC
    NK_INCLUDE_FIXED_TYPES NK_INCLUDE_STANDARD_IO NK_INCLUDE_STANDARD_VARARGS
    NK_INCLUDE_DEFAULT_ALLOCATOR NK_INCLUDE_VERTEX_BUFFER_OUTPUT
    NK_INCLUDE_FONT_BAKING NK_INCLUDE_DEFAULT_FONT
)

add_library(poe_core STATIC src/core/config.c src/core/item.c src/market/market.c src/market/trade_service.c src/market/league_service.c)
target_include_directories(poe_core PUBLIC src)

add_library(poe_application STATIC src/application/application.c)
target_include_directories(poe_application PUBLIC src)
target_link_libraries(poe_application PUBLIC poe_core)

add_library(poe_ui STATIC src/ui/price_check_view.c)
target_include_directories(poe_ui PUBLIC src)
target_link_libraries(poe_ui PUBLIC nuklear poe_application)

add_library(poe_platform STATIC
    src/platform/windows/window.c
    src/platform/windows/overlay_window.c
    src/platform/windows/settings_store.c
    src/platform/windows/market_store.c
    src/platform/windows/poe_ninja_provider.c
)
target_include_directories(poe_platform PUBLIC src)
target_compile_definitions(poe_platform PRIVATE ${POE_WINDOWS_DEFINITIONS})
target_link_libraries(poe_platform PUBLIC poe_core user32 shell32 gdi32 winhttp nuklear)

add_library(poe_renderer STATIC src/renderer/renderer.c)
target_include_directories(poe_renderer PUBLIC src)
target_compile_definitions(poe_renderer PRIVATE ${POE_WINDOWS_DEFINITIONS})

if(POE_RENDERER_D3D12)
    add_library(poe_d3d12 STATIC
        src/renderer/d3d12/d3d12.c
        src/renderer/d3d12/nuklear_d3d12_backend_impl.c
    )
    target_include_directories(poe_d3d12 PRIVATE src ${nuklear_SOURCE_DIR} ${nuklear_SOURCE_DIR}/demo/d3d12)
    target_link_libraries(poe_d3d12 PUBLIC d3d12 dxgi dxguid user32 nuklear poe_ui)
    target_compile_definitions(poe_renderer PRIVATE POE_HAS_D3D12=1)
    target_link_libraries(poe_renderer PUBLIC poe_d3d12 poe_platform)
endif()

if(POE_RENDERER_VULKAN)
    find_package(Vulkan QUIET)
    if(Vulkan_FOUND)
        add_library(poe_vulkan STATIC src/renderer/vulkan/vulkan.c)
        target_include_directories(poe_vulkan PUBLIC src)
        target_link_libraries(poe_vulkan PUBLIC Vulkan::Vulkan)
    else()
        message(WARNING "Vulkan SDK not found; Vulkan capability probe omitted.")
    endif()
endif()

add_executable(poe_price_checker WIN32 src/app/main.c)
target_compile_definitions(poe_price_checker PRIVATE ${POE_WINDOWS_DEFINITIONS})
target_link_libraries(poe_price_checker PRIVATE poe_core poe_application poe_platform poe_renderer)

if(POE_BUILD_TESTS)
    enable_testing()

    add_executable(poe_core_tests tests/config_tests.c)
    target_link_libraries(poe_core_tests PRIVATE poe_core)
    add_test(NAME poe_core_tests COMMAND poe_core_tests)

    add_executable(poe_item_tests tests/item_tests.c)
    target_link_libraries(poe_item_tests PRIVATE poe_core)
    add_test(NAME poe_item_tests COMMAND poe_item_tests)

    add_executable(poe_application_tests tests/application_tests.c)
    target_link_libraries(poe_application_tests PRIVATE poe_application)
    add_test(NAME poe_application_tests COMMAND poe_application_tests)

    add_executable(poe_market_tests tests/market_tests.c)
    target_link_libraries(poe_market_tests PRIVATE poe_core)
    add_test(NAME poe_market_tests COMMAND poe_market_tests)
endif()
