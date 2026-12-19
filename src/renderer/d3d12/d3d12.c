#define WIN32_LEAN_AND_MEAN
#define COBJMACROS
#include "renderer/renderer_internal.h"

#include "platform/windows/window.h"
#include "ui/price_check_view.h"

#include <d3d12.h>
#include <dxgi1_4.h>
#include "renderer/d3d12/nuklear_d3d12_backend.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#define POE_D3D12_FRAME_COUNT 2
#define POE_D3D12_FONT_MIN_SIZE 12
#define POE_D3D12_FONT_MAX_SIZE 36
#define POE_D3D12_FONT_COUNT (POE_D3D12_FONT_MAX_SIZE - POE_D3D12_FONT_MIN_SIZE + 1)

typedef struct PoeD3D12State {
    HWND hwnd;
    PoePriceCheckView ui_view;
    struct nk_font *dpi_fonts[POE_D3D12_FONT_COUNT];
    char system_font_path[MAX_PATH];
    int nuklear_initialized;
    ID3D12Device *device;
    ID3D12CommandQueue *command_queue;
    IDXGISwapChain3 *swap_chain;
    ID3D12DescriptorHeap *rtv_heap;
    ID3D12CommandAllocator *command_allocators[POE_D3D12_FRAME_COUNT];
    ID3D12GraphicsCommandList *command_list;
    ID3D12Fence *fence;
    ID3D12Resource *back_buffers[POE_D3D12_FRAME_COUNT];
    HANDLE fence_event;
    UINT rtv_descriptor_size;
    UINT frame_index;
    UINT width;
    UINT height;
    UINT64 next_fence_value;
    UINT64 frame_fence_values[POE_D3D12_FRAME_COUNT];
} PoeD3D12State;

int poe_d3d12_handle_event(
    void *user_data,
    HWND hwnd,
    UINT message,
    WPARAM wparam,
    LPARAM lparam)
{
    PoeD3D12State *state = (PoeD3D12State *)user_data;
    if (state != NULL && message == WM_KILLFOCUS) {
        poe_price_check_view_cancel_hotkey_capture(&state->ui_view);
    }
    if (state != NULL && message == POE_WINDOW_MESSAGE_OPEN_SETTINGS) {
        poe_price_check_view_handle_key(&state->ui_view, (unsigned int)'4', 1);
        return 1;
    }
    if (state != NULL && (message == WM_KEYDOWN || message == WM_SYSKEYDOWN)) {
        unsigned int modifiers = 0;
        if ((GetKeyState(VK_CONTROL) & 0x8000) != 0) modifiers |= POE_HOTKEY_MOD_CONTROL;
        if ((GetKeyState(VK_MENU) & 0x8000) != 0) modifiers |= POE_HOTKEY_MOD_ALT;
        if ((GetKeyState(VK_SHIFT) & 0x8000) != 0) modifiers |= POE_HOTKEY_MOD_SHIFT;
        if ((GetKeyState(VK_LWIN) & 0x8000) != 0 ||
            (GetKeyState(VK_RWIN) & 0x8000) != 0) modifiers |= POE_HOTKEY_MOD_WINDOWS;
        if (poe_price_check_view_capture_hotkey(&state->ui_view, (unsigned int)wparam, modifiers))
            return 1;
        if ((modifiers & POE_HOTKEY_MOD_CONTROL) != 0)
            poe_price_check_view_handle_key(&state->ui_view, (unsigned int)wparam, 1);
    }
    return nk_d3d12_handle_event(hwnd, message, wparam, lparam);
}

static void poe_d3d12_input_begin(void *opaque_state)
{
    PoeD3D12State *state = (PoeD3D12State *)opaque_state;
    if (state != NULL && state->ui_view.context != NULL) {
        nk_input_begin(state->ui_view.context);
    }
}

static void poe_d3d12_input_end(void *opaque_state)
{
    PoeD3D12State *state = (PoeD3D12State *)opaque_state;
    if (state != NULL && state->ui_view.context != NULL) {
        nk_input_end(state->ui_view.context);
    }
}

static void poe_d3d12_update_dpi_font(PoeD3D12State *state)
{
    UINT dpi;
    UINT font_size;
    UINT font_index;
    float scale;

    if (state == NULL || state->ui_view.context == NULL) return;

    dpi = GetDpiForWindow(state->hwnd);
    scale = (float)dpi / 96.0f;
    if (state->ui_view.application != NULL)
        scale *= state->ui_view.application->settings.ui_scale;

    /*
     * Use a font baked at the effective pixel size instead of scaling one of
     * a few widely spaced atlas sizes. This avoids fractional bitmap scaling
     * at common 100%, 125%, 150% and 200% display scales.
     */
    font_size = (UINT)(12.0f * scale + 0.5f);
    if (font_size < POE_D3D12_FONT_MIN_SIZE)
        font_size = POE_D3D12_FONT_MIN_SIZE;
    if (font_size > POE_D3D12_FONT_MAX_SIZE)
        font_size = POE_D3D12_FONT_MAX_SIZE;

    font_index = font_size - POE_D3D12_FONT_MIN_SIZE;
    if (state->dpi_fonts[font_index] != NULL) {
        nk_style_set_font(state->ui_view.context, &state->dpi_fonts[font_index]->handle);
    }
}

static void poe_d3d12_release_back_buffers(PoeD3D12State *state)
{
    UINT index;

    for (index = 0; index < POE_D3D12_FRAME_COUNT; ++index) {
        if (state->back_buffers[index] != NULL) {
            ID3D12Resource_Release(state->back_buffers[index]);
            state->back_buffers[index] = NULL;
        }
    }
}

static int poe_d3d12_wait_for_fence(PoeD3D12State *state, UINT64 value)
{
    if (ID3D12Fence_GetCompletedValue(state->fence) >= value) {
        return 1;
    }

    if (FAILED(ID3D12Fence_SetEventOnCompletion(state->fence, value, state->fence_event))) {
        return 0;
    }

    return WaitForSingleObject(state->fence_event, INFINITE) == WAIT_OBJECT_0;
}

static int poe_d3d12_wait_idle(PoeD3D12State *state)
{
    UINT64 value = state->next_fence_value++;

    if (FAILED(ID3D12CommandQueue_Signal(state->command_queue, state->fence, value))) {
        return 0;
    }

    return poe_d3d12_wait_for_fence(state, value);
}

static int poe_d3d12_create_back_buffers(PoeD3D12State *state)
{
    D3D12_CPU_DESCRIPTOR_HANDLE handle;
    UINT index;

    /*
     * On Win32 the C ABI writes the handle through an out-parameter and
     * returns that pointer. The COBJMACROS helper therefore takes two arguments.
     */
    ID3D12DescriptorHeap_GetCPUDescriptorHandleForHeapStart(state->rtv_heap, &handle);

    for (index = 0; index < POE_D3D12_FRAME_COUNT; ++index) {
        if (FAILED(IDXGISwapChain_GetBuffer(
                (IDXGISwapChain *)state->swap_chain,
                index,
                &IID_ID3D12Resource,
                (void **)&state->back_buffers[index]))) {
            poe_d3d12_release_back_buffers(state);
            return 0;
        }

        ID3D12Device_CreateRenderTargetView(state->device, state->back_buffers[index], NULL, handle);
        handle.ptr += state->rtv_descriptor_size;
    }

    state->frame_index = IDXGISwapChain3_GetCurrentBackBufferIndex(state->swap_chain);
    return 1;
}

static int poe_d3d12_resize(PoeD3D12State *state, UINT width, UINT height)
{
    HRESULT result;

    if (width == 0 || height == 0) {
        return 1;
    }

    if (width == state->width && height == state->height) {
        return 1;
    }

    if (!poe_d3d12_wait_idle(state)) {
        return 0;
    }

    poe_d3d12_release_back_buffers(state);

    result = IDXGISwapChain_ResizeBuffers(
        (IDXGISwapChain *)state->swap_chain,
        POE_D3D12_FRAME_COUNT,
        width,
        height,
        DXGI_FORMAT_R8G8B8A8_UNORM,
        0);

    if (FAILED(result)) {
        return 0;
    }

    state->width = width;
    state->height = height;
    if (!poe_d3d12_create_back_buffers(state)) {
        return 0;
    }
    if (state->nuklear_initialized) {
        nk_d3d12_resize((int)width, (int)height);
    }
    return 1;
}

static void poe_d3d12_destroy(void *opaque_state)
{
    PoeD3D12State *state = (PoeD3D12State *)opaque_state;
    UINT index;

    if (state == NULL) {
        return;
    }

    if (state->command_queue != NULL &&
        state->fence != NULL &&
        state->fence_event != NULL) {
        (void)poe_d3d12_wait_idle(state);
    }

    if (state->nuklear_initialized) {
        nk_d3d12_shutdown();
        state->nuklear_initialized = 0;
    }

    poe_d3d12_release_back_buffers(state);

    if (state->command_list != NULL) {
        ID3D12GraphicsCommandList_Release(state->command_list);
    }

    for (index = 0; index < POE_D3D12_FRAME_COUNT; ++index) {
        if (state->command_allocators[index] != NULL) {
            ID3D12CommandAllocator_Release(state->command_allocators[index]);
        }
    }

    if (state->rtv_heap != NULL) {
        ID3D12DescriptorHeap_Release(state->rtv_heap);
    }
    if (state->swap_chain != NULL) {
        IDXGISwapChain_Release((IDXGISwapChain *)state->swap_chain);
    }
    if (state->fence != NULL) {
        ID3D12Fence_Release(state->fence);
    }
    if (state->command_queue != NULL) {
        ID3D12CommandQueue_Release(state->command_queue);
    }
    if (state->device != NULL) {
        ID3D12Device_Release(state->device);
    }
    if (state->fence_event != NULL) {
        CloseHandle(state->fence_event);
    }

    free(state);
}

static int poe_d3d12_present(void *opaque_state)
{
    PoeD3D12State *state = (PoeD3D12State *)opaque_state;
    D3D12_RESOURCE_BARRIER barrier;
    D3D12_CPU_DESCRIPTOR_HANDLE rtv_handle;
    D3D12_VIEWPORT viewport;
    D3D12_RECT scissor;
    ID3D12CommandList *command_lists[1];
    UINT64 fence_value;
    HRESULT result;

    if (state == NULL) {
        return 0;
    }

    {
        RECT client_rect;

        if (!GetClientRect(state->hwnd, &client_rect)) {
            return 0;
        }

        if (!poe_d3d12_resize(
                state,
                (UINT)(client_rect.right - client_rect.left),
                (UINT)(client_rect.bottom - client_rect.top))) {
            return 0;
        }
    }

    if (!poe_d3d12_wait_for_fence(state, state->frame_fence_values[state->frame_index])) {
        return 0;
    }

    if (FAILED(ID3D12CommandAllocator_Reset(state->command_allocators[state->frame_index]))) {
        return 0;
    }

    if (FAILED(ID3D12GraphicsCommandList_Reset(
            state->command_list,
            state->command_allocators[state->frame_index],
            NULL))) {
        return 0;
    }

    memset(&barrier, 0, sizeof(barrier));
    barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    barrier.Transition.pResource = state->back_buffers[state->frame_index];
    barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
    barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_PRESENT;
    barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_RENDER_TARGET;
    ID3D12GraphicsCommandList_ResourceBarrier(state->command_list, 1, &barrier);

    ID3D12DescriptorHeap_GetCPUDescriptorHandleForHeapStart(state->rtv_heap, &rtv_handle);
    rtv_handle.ptr += (SIZE_T)state->frame_index * state->rtv_descriptor_size;

    viewport.TopLeftX = 0.0f;
    viewport.TopLeftY = 0.0f;
    viewport.Width = (FLOAT)state->width;
    viewport.Height = (FLOAT)state->height;
    viewport.MinDepth = 0.0f;
    viewport.MaxDepth = 1.0f;
    scissor.left = 0;
    scissor.top = 0;
    scissor.right = (LONG)state->width;
    scissor.bottom = (LONG)state->height;

    ID3D12GraphicsCommandList_RSSetViewports(state->command_list, 1, &viewport);
    ID3D12GraphicsCommandList_RSSetScissorRects(state->command_list, 1, &scissor);
    ID3D12GraphicsCommandList_OMSetRenderTargets(state->command_list, 1, &rtv_handle, FALSE, NULL);

    {
        const FLOAT clear_color[4] = { 0.075f, 0.085f, 0.105f, 1.0f };
        ID3D12GraphicsCommandList_ClearRenderTargetView(state->command_list, rtv_handle, clear_color, 0, NULL);
    }

    poe_price_check_view_set_scale(&state->ui_view,
        poe_window_get_scale(&(PoeWindow){ .hwnd = state->hwnd }) *
        (state->ui_view.application != NULL ? state->ui_view.application->settings.ui_scale : 1.0f));
    poe_d3d12_update_dpi_font(state);
    poe_price_check_view_build(&state->ui_view, (int)state->width, (int)state->height);
    nk_d3d12_render(state->command_list, NK_ANTI_ALIASING_ON, state->frame_index);

    barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_RENDER_TARGET;
    barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_PRESENT;
    ID3D12GraphicsCommandList_ResourceBarrier(state->command_list, 1, &barrier);

    if (FAILED(ID3D12GraphicsCommandList_Close(state->command_list))) {
        return 0;
    }

    command_lists[0] = (ID3D12CommandList *)state->command_list;
    ID3D12CommandQueue_ExecuteCommandLists(state->command_queue, 1, command_lists);

    result = IDXGISwapChain_Present((IDXGISwapChain *)state->swap_chain, 1, 0);
    if (FAILED(result)) {
        return 0;
    }

    fence_value = state->next_fence_value++;
    if (FAILED(ID3D12CommandQueue_Signal(state->command_queue, state->fence, fence_value))) {
        return 0;
    }

    /* Each swap-chain frame owns independent UI upload, vertex, index and CBV resources. */
    state->frame_fence_values[state->frame_index] = fence_value;
    state->frame_index = IDXGISwapChain3_GetCurrentBackBufferIndex(state->swap_chain);
    return 1;
}

int poe_d3d12_create(PoeRenderer *renderer, PoeWindow *window)
{
    PoeD3D12State *state;
    IDXGIFactory4 *factory = NULL;
    IDXGISwapChain1 *swap_chain_1 = NULL;
    D3D12_COMMAND_QUEUE_DESC queue_desc;
    D3D12_DESCRIPTOR_HEAP_DESC heap_desc;
    DXGI_SWAP_CHAIN_DESC1 swap_desc;
    RECT client_rect;
    HRESULT result;
    UINT index;

    if (renderer == NULL || window == NULL || window->hwnd == NULL) {
        return 0;
    }

    state = (PoeD3D12State *)calloc(1, sizeof(*state));
    if (state == NULL) {
        return 0;
    }

    state->hwnd = window->hwnd;
    {
        char windows_directory[MAX_PATH];
        UINT path_length = GetWindowsDirectoryA(windows_directory, MAX_PATH);
        if (path_length > 0 && path_length < MAX_PATH) {
            (void)snprintf(state->system_font_path, sizeof(state->system_font_path),
                "%s\\Fonts\\SegUIVar.ttf", windows_directory);
            if (GetFileAttributesA(state->system_font_path) == INVALID_FILE_ATTRIBUTES) {
                (void)snprintf(state->system_font_path, sizeof(state->system_font_path),
                    "%s\\Fonts\\segoeui.ttf", windows_directory);
            }
        }
    }
    state->next_fence_value = 1;
    if (!GetClientRect(window->hwnd, &client_rect)) {
        poe_d3d12_destroy(state);
        return 0;
    }

    state->width = (UINT)(client_rect.right - client_rect.left);
    state->height = (UINT)(client_rect.bottom - client_rect.top);
    if (state->width == 0 || state->height == 0) {
        state->width = 1100;
        state->height = 720;
    }

    result = D3D12CreateDevice(NULL, D3D_FEATURE_LEVEL_11_0, &IID_ID3D12Device, (void **)&state->device);
    if (FAILED(result)) {
        poe_d3d12_destroy(state);
        return 0;
    }

    memset(&queue_desc, 0, sizeof(queue_desc));
    queue_desc.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
    result = ID3D12Device_CreateCommandQueue(
        state->device, &queue_desc, &IID_ID3D12CommandQueue, (void **)&state->command_queue);
    if (FAILED(result)) {
        poe_d3d12_destroy(state);
        return 0;
    }

    result = CreateDXGIFactory1(&IID_IDXGIFactory4, (void **)&factory);
    if (FAILED(result)) {
        poe_d3d12_destroy(state);
        return 0;
    }

    memset(&swap_desc, 0, sizeof(swap_desc));
    swap_desc.Width = state->width;
    swap_desc.Height = state->height;
    swap_desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    swap_desc.SampleDesc.Count = 1;
    swap_desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    swap_desc.BufferCount = POE_D3D12_FRAME_COUNT;
    swap_desc.Scaling = DXGI_SCALING_STRETCH;
    swap_desc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
    swap_desc.AlphaMode = DXGI_ALPHA_MODE_IGNORE;

    result = IDXGIFactory2_CreateSwapChainForHwnd(
        (IDXGIFactory2 *)factory,
        (IUnknown *)state->command_queue,
        window->hwnd,
        &swap_desc,
        NULL,
        NULL,
        &swap_chain_1);
    if (SUCCEEDED(result)) {
        result = IDXGISwapChain_QueryInterface(
            (IDXGISwapChain *)swap_chain_1, &IID_IDXGISwapChain3, (void **)&state->swap_chain);
    }
    if (swap_chain_1 != NULL) {
        IDXGISwapChain_Release((IDXGISwapChain *)swap_chain_1);
    }
    if (SUCCEEDED(result)) {
        (void)IDXGIFactory_MakeWindowAssociation((IDXGIFactory *)factory, window->hwnd, DXGI_MWA_NO_ALT_ENTER);
    }
    if (factory != NULL) {
        IDXGIFactory_Release((IDXGIFactory *)factory);
    }
    if (FAILED(result)) {
        poe_d3d12_destroy(state);
        return 0;
    }

    memset(&heap_desc, 0, sizeof(heap_desc));
    heap_desc.NumDescriptors = POE_D3D12_FRAME_COUNT;
    heap_desc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
    result = ID3D12Device_CreateDescriptorHeap(
        state->device, &heap_desc, &IID_ID3D12DescriptorHeap, (void **)&state->rtv_heap);
    if (FAILED(result)) {
        poe_d3d12_destroy(state);
        return 0;
    }
    state->rtv_descriptor_size = ID3D12Device_GetDescriptorHandleIncrementSize(
        state->device, D3D12_DESCRIPTOR_HEAP_TYPE_RTV);

    for (index = 0; index < POE_D3D12_FRAME_COUNT; ++index) {
        result = ID3D12Device_CreateCommandAllocator(
            state->device,
            D3D12_COMMAND_LIST_TYPE_DIRECT,
            &IID_ID3D12CommandAllocator,
            (void **)&state->command_allocators[index]);
        if (FAILED(result)) {
            poe_d3d12_destroy(state);
            return 0;
        }
    }

    result = ID3D12Device_CreateCommandList(
        state->device,
        0,
        D3D12_COMMAND_LIST_TYPE_DIRECT,
        state->command_allocators[0],
        NULL,
        &IID_ID3D12GraphicsCommandList,
        (void **)&state->command_list);
    if (FAILED(result)) {
        poe_d3d12_destroy(state);
        return 0;
    }
    if (FAILED(ID3D12GraphicsCommandList_Close(state->command_list))) {
        poe_d3d12_destroy(state);
        return 0;
    }

    result = ID3D12Device_CreateFence(
        state->device, 0, D3D12_FENCE_FLAG_NONE, &IID_ID3D12Fence, (void **)&state->fence);
    if (FAILED(result)) {
        poe_d3d12_destroy(state);
        return 0;
    }

    state->fence_event = CreateEventW(NULL, FALSE, FALSE, NULL);
    if (state->fence_event == NULL) {
        poe_d3d12_destroy(state);
        return 0;
    }

    if (!poe_d3d12_create_back_buffers(state)) {
        poe_d3d12_destroy(state);
        return 0;
    }

    {
        struct nk_context *context;
        struct nk_font_atlas *font_atlas = NULL;
        ID3D12CommandList *upload_lists[1];
        UINT64 upload_fence;

        context = nk_d3d12_init(
            state->device,
            (int)state->width,
            (int)state->height,
            512u * 1024u,
            128u * 1024u,
            0);
        if (context == NULL) {
            poe_d3d12_destroy(state);
            return 0;
        }

        state->nuklear_initialized = 1;
        poe_price_check_view_init(&state->ui_view, context);
        poe_price_check_view_set_application(&state->ui_view, renderer->application);

        nk_d3d12_font_stash_begin(&font_atlas);
        if (font_atlas != NULL) {
            UINT font_index;
            for (font_index = 0; font_index < POE_D3D12_FONT_COUNT; ++font_index) {
                struct nk_font_config font_config =
                    nk_font_config((float)(POE_D3D12_FONT_MIN_SIZE + font_index));

                /*
                 * Oversampling improves edge coverage when the atlas is baked.
                 * Keep pixel snapping disabled so sub-pixel glyph positioning
                 * remains available to Nuklear's layout.
                 */
                font_config.oversample_h = 3;
                font_config.oversample_v = 2;
                font_config.pixel_snap = NK_FALSE;

                state->dpi_fonts[font_index] = nk_font_atlas_add_from_file(
                    font_atlas,
                    state->system_font_path,
                    (float)(POE_D3D12_FONT_MIN_SIZE + font_index),
                    &font_config);
            }
            if (state->dpi_fonts[0] == NULL) {
                struct nk_font *fallback = nk_font_atlas_add_default(font_atlas, 16.0f, NULL);
                for (font_index = 0; font_index < POE_D3D12_FONT_COUNT; ++font_index)
                    state->dpi_fonts[font_index] = fallback;
            } else {
                font_atlas->default_font = state->dpi_fonts[0];
            }
        }

        if (FAILED(ID3D12CommandAllocator_Reset(state->command_allocators[0])) ||
            FAILED(ID3D12GraphicsCommandList_Reset(
                state->command_list,
                state->command_allocators[0],
                NULL))) {
            poe_d3d12_destroy(state);
            return 0;
        }

        if (!nk_d3d12_font_stash_end(state->command_list)) {
            poe_d3d12_destroy(state);
            return 0;
        }
        if (FAILED(ID3D12GraphicsCommandList_Close(state->command_list))) {
            poe_d3d12_destroy(state);
            return 0;
        }

        upload_lists[0] = (ID3D12CommandList *)state->command_list;
        ID3D12CommandQueue_ExecuteCommandLists(
            state->command_queue,
            1,
            upload_lists);

        upload_fence = state->next_fence_value++;
        if (FAILED(ID3D12CommandQueue_Signal(
                state->command_queue,
                state->fence,
                upload_fence)) ||
            !poe_d3d12_wait_for_fence(state, upload_fence)) {
            poe_d3d12_destroy(state);
            return 0;
        }

        state->frame_fence_values[0] = upload_fence;
        nk_d3d12_font_stash_cleanup();
        (void)font_atlas;
    }

    renderer->state = state;
    renderer->ui_context = state->ui_view.context;
    renderer->ui_view = &state->ui_view;
    renderer->destroy = poe_d3d12_destroy;
    renderer->input_begin = poe_d3d12_input_begin;
    renderer->input_end = poe_d3d12_input_end;
    renderer->present = poe_d3d12_present;
    renderer->handle_event = poe_d3d12_handle_event;
    return 1;
}
