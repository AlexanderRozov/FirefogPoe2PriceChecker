#include "core/config.h"
#include "application/application.h"
#include "platform/windows/settings_store.h"
#include "platform/windows/window.h"
#include "renderer/renderer.h"

static int poe_app_run(void)
{
    PoeAppConfig config;
    PoeApplicationState application;
    PoeWindow window;
    PoeRenderer *renderer = NULL;
    int exit_code = 0;

    poe_config_defaults(&config);
    (void)poe_settings_load(&config);
    if (config.backend == POE_BACKEND_VULKAN) config.backend = POE_BACKEND_AUTO;
    poe_application_init(&application, &config);

    if (!poe_window_create(&window, L"Firefog PoE2 Price Checker")) {
        MessageBoxW(NULL, L"The application window could not be created.",
            L"Startup error", MB_OK | MB_ICONERROR);
        return 1;
    }

    if (!poe_renderer_create(&renderer, config.backend, &window, &application)) {
        MessageBoxW(window.hwnd, L"Direct3D 12 initialization failed. Check the graphics driver and Windows version.",
            L"Renderer error", MB_OK | MB_ICONERROR);
        exit_code = 2;
        goto cleanup;
    }

    while (!window.closing) {
        poe_renderer_input_begin(renderer);
        poe_window_events(&window);
        poe_renderer_input_end(renderer);
        if (window.closing) break;
        if (!poe_renderer_present(renderer)) {
            MessageBoxW(window.hwnd, L"The renderer could not present a frame. The application will close.",
                L"Rendering error", MB_OK | MB_ICONERROR);
            exit_code = 3;
            break;
        }
        Sleep(1);
    }

cleanup:
    poe_renderer_destroy(renderer);
    (void)poe_settings_save(&application.settings);
    poe_window_destroy(&window);
    return exit_code;
}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE previous_instance, PWSTR command_line, int show_command)
{
    (void)instance;
    (void)previous_instance;
    (void)command_line;
    (void)show_command;
    return poe_app_run();
}
