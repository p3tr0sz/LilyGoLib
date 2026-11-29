/**
 * @file      web_tool_lifecycle_dev.cpp
 * @brief     Simulator-only test hooks for the app lifecycle (docs/web-api.md, Test hooks). Never
 *            built for the watch.
 *
 *            GET  /api/_dev/resources       → {app, held}: the open app and what its lease holds
 *            POST /api/_dev/launch {name}   → the same, after opening the app the way a tap in
 *                                             the app list does (404 for an unknown name)
 *
 *            Closing is the /api/input back swipe, as on the watch.
 */
#include "web_tools.h"

#if FACTORY_WEB && !defined(ARDUINO)

#include "ui_define.h"
#include "ui_watch_shell.h"
#include "lifecycle/open_app_lease.h"

#include <chrono>
#include <thread>

/* {"app":"BLE Scan","held":["Bluetooth"]} — read on the UI thread, where the lease lives. */
static std::string lifecycle_json(void)
{
    std::string j = "{\"app\":";
    web_json_str(j, web_hw_current_app());
    j += ",\"held\":[";
    web_ui_run([&] {
        const app_resource_t *const *held = open_app_lease_held();
        for (size_t i = 0; held && held[i]; i++) {
            if (i) j += ",";
            web_json_str(j, held[i]->name);
        }
    });
    return j + "]}";
}

static void launch_like_a_tap(const char *name)
{
    const ui_app_entry_t *entry = ui_app_registry_find(name);
    if (!entry) return;
#if FACTORY_WATCH_UI
    watch_shell_launch(entry->app_func, WATCH_VIEW_FACE);
#else
    ui_launch_app(entry->app_func);
#endif
}

static void dev_launch(web_req_t *r)
{
    std::string body, name;
    if (!tools_read_json(r, body, 256)) return;
    if (!web_json_get_str(body, "name", name) || name.empty()) {
        web_resp_error(r, 400, "bad_request", "name: an app list name");
        return;
    }
    bool known = false;
    web_ui_run([&] {
        known = ui_app_registry_find(name.c_str()) != NULL;
#if FACTORY_WATCH_UI
        if (known) watch_shell_wake();          /* screen on, as the tap would find it */
#endif
    });
    if (!known) {
        web_resp_error(r, 404, "not_found", "no app with that name");
        return;
    }
#if FACTORY_WATCH_UI
    /* A wake ignores taps for a moment, as on the watch: launch once that has passed. */
    for (int i = 0; i < 40; i++) {
        bool guarded = false;
        web_ui_run([&] { guarded = watch_shell_input_guard_active(); });
        if (!guarded) break;
        std::this_thread::sleep_for(std::chrono::milliseconds(25));
    }
#endif
    web_ui_run([&] { launch_like_a_tap(name.c_str()); });
    web_resp_json(r, 200, lifecycle_json());
}

bool web_lifecycle_dev_handle(web_req_t *r)
{
    if (tools_is(r, "GET", "/api/_dev/resources")) return web_resp_json(r, 200, lifecycle_json()), true;
    if (tools_is(r, "POST", "/api/_dev/launch")) return dev_launch(r), true;
    return false;
}

#endif /* FACTORY_WEB && !ARDUINO */
