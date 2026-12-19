#include "core/config.h"
#include "application/application.h"
#include "platform/windows/settings_store.h"
#include "platform/windows/window.h"
#include "platform/windows/overlay_window.h"
#include "platform/windows/poe_ninja_provider.h"
#include "market/league_service.h"
#include "renderer/renderer.h"

#include <stdio.h>
#include <string.h>

static int poe_app_load_history_item(void *user_data, const char *item_text)
{
    PoeApplicationIntent intent;
    memset(&intent, 0, sizeof(intent));
    intent.type = POE_INTENT_CHECK_ITEM;
    intent.data.item_text = item_text;
    return poe_application_dispatch((PoeApplicationState *)user_data, &intent);
}

static const char *poe_app_get_history_item(void *user_data, size_t index)
{
    const PoeApplicationState *application = (const PoeApplicationState *)user_data;
    if (application == NULL || index >= application->recent_count) return NULL;
    return application->recent[index].item.raw_text;
}

static int poe_app_config_equal(const PoeAppConfig *left, const PoeAppConfig *right)
{
    unsigned int index;
    if (left->backend != right->backend ||
        left->language != right->language ||
        left->theme != right->theme ||
        strcmp(left->selected_league_id, right->selected_league_id) != 0 ||
        left->ui_scale != right->ui_scale ||
        left->start_minimized != right->start_minimized ||
        left->minimize_to_tray != right->minimize_to_tray ||
        left->close_to_tray != right->close_to_tray ||
        left->always_on_top != right->always_on_top ||
        left->confirm_clear_history != right->confirm_clear_history ||
        left->overlay_enabled != right->overlay_enabled ||
        left->overlay_x != right->overlay_x || left->overlay_y != right->overlay_y ||
        left->overlay_opacity != right->overlay_opacity ||
        left->overlay_click_through != right->overlay_click_through ||
        left->overlay_show_item_info != right->overlay_show_item_info ||
        left->overlay_show_price_check != right->overlay_show_price_check ||
        left->overlay_show_status != right->overlay_show_status) return 0;
    for (index = 0; index < POE_HOTKEY_ACTION_COUNT; ++index) {
        if (left->hotkeys[index].virtual_key != right->hotkeys[index].virtual_key ||
            left->hotkeys[index].modifiers != right->hotkeys[index].modifiers ||
            left->hotkeys[index].enabled != right->hotkeys[index].enabled) return 0;
    }
    return 1;
}

typedef struct PoeLeagueCatalogLoad {
    PoeLeagueService *service;
    PoeLeagueCatalog catalog;
    int force_refresh;
    int succeeded;
} PoeLeagueCatalogLoad;

static DWORD WINAPI poe_app_league_catalog_worker(void *user_data)
{
    PoeLeagueCatalogLoad *load = (PoeLeagueCatalogLoad *)user_data;
    const PoeLeagueCatalog *catalog;
    if (load == NULL || load->service == NULL) return 0;
    load->succeeded = poe_league_service_refresh(load->service,
        (uint64_t)GetTickCount64(), load->force_refresh) == POE_LEAGUE_REFRESH_OK;
    catalog = poe_league_service_catalog(load->service);
    if (catalog != NULL) load->catalog = *catalog;
    else load->succeeded = 0;
    return 0;
}

static int poe_app_run(void)
{
    PoeAppConfig config;
    PoeApplicationState application;
    PoeWindow window;
    PoeOverlayWindow overlay;
    PoeRenderer *renderer = NULL;
    HANDLE league_catalog_thread = NULL;
    PoeLeagueCatalogLoad league_catalog_load;
    PoeLeagueService league_service;
    size_t loaded_history_count = 0;
    unsigned long long last_history_save_attempt = 0;
    PoeAppConfig last_applied_settings;
    int exit_code = 0;

    memset(&overlay, 0, sizeof(overlay));
    poe_config_defaults(&config);
    (void)poe_settings_load(&config);
    if (config.backend == POE_BACKEND_VULKAN) config.backend = POE_BACKEND_AUTO;
    poe_application_init(&application, &config);
    (void)poe_history_load(poe_app_load_history_item, &application, &loaded_history_count);
    last_history_save_attempt = application.history_revision;
    if (loaded_history_count > 0) {
        (void)snprintf(application.status, sizeof(application.status),
            "Loaded %u saved item checks.", (unsigned)loaded_history_count);
    }

    if (!poe_window_create(&window, L"Firefog PoE2 Price Checker", &application.settings)) {
        wchar_t error_message[256];
        (void)swprintf_s(error_message, sizeof(error_message) / sizeof(error_message[0]),
            L"The application window could not be created. Win32 error: %lu.",
            (unsigned long)window.creation_error);
        MessageBoxW(NULL, error_message, L"Startup error", MB_OK | MB_ICONERROR);
        (void)poe_settings_save(&application.settings);
        (void)poe_history_save(application.recent_count, poe_app_get_history_item, &application);
        return 1;
    }
    if (!window.tray_added) {
        (void)snprintf(application.status, sizeof(application.status),
            "The main window started, but the system tray icon could not be registered.");
    }

    if (!poe_overlay_window_create(&overlay, &application) && application.settings.overlay_enabled) {
        (void)snprintf(application.status, sizeof(application.status),
            "Overlay window initialization failed; the main application remains available.");
    }

    if (!poe_renderer_create(&renderer, config.backend, &window, &application)) {
        MessageBoxW(window.hwnd, L"Direct3D 12 initialization failed. Check the graphics driver and Windows version.",
            L"Renderer error", MB_OK | MB_ICONERROR);
        exit_code = 2;
        goto cleanup;
    }

    last_applied_settings = application.settings;
    memset(&league_catalog_load, 0, sizeof(league_catalog_load));
    poe_league_service_init(&league_service, poe_ninja_league_catalog_provider,
        NULL, 30ULL * 60ULL * 1000ULL);
    league_catalog_load.service = &league_service;
    league_catalog_load.force_refresh = 0;
    league_catalog_thread = CreateThread(NULL, 0, poe_app_league_catalog_worker,
        &league_catalog_load, 0, NULL);
    if (league_catalog_thread == NULL) application.league_catalog_state = -1;
    if (poe_window_hotkeys_have_errors(&window))
        (void)snprintf(application.status, sizeof(application.status),
            "One or more global shortcuts could not be registered. They may be used by another application.");
    while (!window.closing) {
        if (league_catalog_thread != NULL &&
            WaitForSingleObject(league_catalog_thread, 0) == WAIT_OBJECT_0) {
            if (league_catalog_load.succeeded) {
                application.league_catalog = league_catalog_load.catalog;
                application.league_catalog_state = 1;
            } else {
                application.league_catalog_state = -1;
            }
            CloseHandle(league_catalog_thread);
            league_catalog_thread = NULL;
        }
        if (application.league_refresh_requested && league_catalog_thread == NULL) {
            application.league_refresh_requested = 0;
            memset(&league_catalog_load, 0, sizeof(league_catalog_load));
            league_catalog_load.service = &league_service;
            league_catalog_load.force_refresh = 1;
            application.league_catalog_state = 0;
            league_catalog_thread = CreateThread(NULL, 0, poe_app_league_catalog_worker,
                &league_catalog_load, 0, NULL);
            if (league_catalog_thread == NULL) application.league_catalog_state = -1;
        }
        poe_renderer_input_begin(renderer);
        poe_window_events(&window);
        poe_renderer_input_end(renderer);
        if (window.closing) break;
        {
            int overlay_toggle_requests = poe_window_take_overlay_toggle_request(&window);
            if ((overlay_toggle_requests & 1) != 0) {
                if (overlay.hwnd != NULL) {
                    application.settings.overlay_enabled = !application.settings.overlay_enabled;
                    poe_overlay_window_apply_settings(&overlay);
                } else {
                    (void)snprintf(application.status, sizeof(application.status),
                        "Overlay window is unavailable; check the application startup diagnostics.");
                }
            }
        }
        poe_overlay_window_refresh(&overlay);
        if (!poe_app_config_equal(&last_applied_settings, &application.settings)) {
            poe_window_apply_settings(&window, &application.settings);
            poe_overlay_window_apply_settings(&overlay);
            if (overlay.hwnd == NULL && application.settings.overlay_enabled)
                (void)snprintf(application.status, sizeof(application.status),
                    "Overlay window is unavailable; the preference was saved but cannot be displayed.");
            if (poe_window_hotkeys_have_errors(&window))
                (void)snprintf(application.status, sizeof(application.status),
                    "One or more global shortcuts could not be registered. They may be used by another application.");
            (void)poe_settings_save(&application.settings);
            last_applied_settings = application.settings;
        }
        if (!IsWindowVisible(window.hwnd)) {
            Sleep(20);
            continue;
        }
        if (!poe_renderer_present(renderer)) {
            MessageBoxW(window.hwnd, L"The renderer could not present a frame. The application will close.",
                L"Rendering error", MB_OK | MB_ICONERROR);
            exit_code = 3;
            break;
        }
        if (application.history_revision != last_history_save_attempt) {
            last_history_save_attempt = application.history_revision;
            (void)poe_history_save(application.recent_count, poe_app_get_history_item, &application);
        }
        Sleep(1);
    }

cleanup:
    if (league_catalog_thread != NULL) {
        (void)WaitForSingleObject(league_catalog_thread, INFINITE);
        CloseHandle(league_catalog_thread);
    }
    poe_renderer_destroy(renderer);
    poe_overlay_window_destroy(&overlay);
    (void)poe_settings_save(&application.settings);
    (void)poe_history_save(application.recent_count, poe_app_get_history_item, &application);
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
