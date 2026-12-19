#include "core/config.h"
#include "platform/windows/window.h"
#include "renderer/renderer.h"

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE previous_instance, PWSTR command_line, int show_command)
{
    PoeAppConfig config;
    PoeWindow window;
    PoeRenderer *renderer = NULL;
    int exit_code = 0;

    (void)instance;
    (void)previous_instance;
    (void)command_line;
    (void)show_command;

    poe_config_defaults(&config);

    if (!poe_window_create(&window, L"Firefog PoE2 Price Checker")) {
        MessageBoxW(NULL, L"Could not create the application window.", L"Startup error", MB_ICONERROR);
        return 1;
    }

    if (!poe_renderer_create(&renderer, config.backend, &window)) {
        MessageBoxW(
            window.hwnd,
            L"Direct3D 12 could not be initialized. Check the graphics driver and Windows version.",
            L"Renderer error",
            MB_ICONERROR);
        poe_window_destroy(&window);
        return 2;
    }

    while (!window.closing) {
        poe_window_events(&window);

        if (!window.closing && !poe_renderer_present(renderer)) {
            MessageBoxW(
                window.hwnd,
                L"The Direct3D 12 frame could not be presented. The renderer will be shut down.",
                L"Rendering error",
                MB_ICONERROR);
            exit_code = 3;
            break;
        }

        Sleep(1);
    }

    poe_renderer_destroy(renderer);
    poe_window_destroy(&window);
    return exit_code;
}
