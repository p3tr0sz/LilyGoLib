/**
 * @file      web_tool_lifecycle_dev.cpp
 * @brief     Simulator-only test hooks for the app lifecycle (docs/web-api.md, Test hooks). Never
 *            built for the watch.
 *
 *            GET  /api/_dev/resources        → {app, held, paused, list_problems, holders, gates,
 *                                              wifi_switch, message_open, lvgl_blocks}: the open
 *                                              app, what its lease holds, the services it pauses,
 *                                              apps whose list of resources contradicts itself, the
 *                                              holders of each shared resource, the state of each
 *                                              gate (Wi-Fi, the web desktop's link) and of the
 *                                              user's Wi-Fi switch, whether a pop-up message is on
 *                                              the screen, and how many blocks of memory LVGL
 *                                              holds: what an app leaves behind of its widgets,
 *                                              styles and timers shows there
 *            POST /api/_dev/launch {name}    → the same, after opening the app the way a tap in
 *                                              the app list does (404 for an unknown name)
 *            POST /api/_dev/close            → closes the open app from outside; 409 for an old app,
 *                                              which only ends in its own back handler
 *            POST /api/_dev/refuse {resource} → the next acquire of that resource fails, or for
 *                                              "Web server" its next stop
 *            POST /api/_dev/wifi-switch {on}  → the user's Wi-Fi switch (the quick-settings tile)
 *                                              turned on or off, saved; answers as resources
 *            POST /api/_dev/network {down_ms, emit?, unasked?} → after this answer the web desktop's
 *                                              network link goes down (web_server_link_down),
 *                                              `emit` is published while it is down, and the
 *                                              link comes back after down_ms. Like for an app, the
 *                                              running requests end first; when one does not, the
 *                                              link stays up and the log says why, unless
 *                                              `unasked`: then the server runs on without it
 *            POST /api/_dev/server {off_ms}  → after this answer the web server is switched off, as on
 *                                              the watch's "Web desktop" page, and on again after off_ms
 *            POST /api/_dev/slow {ms}        → answers after ms, without using its connection
 *
 *            A person closes with the /api/input back swipe, as on the watch.
 */
#include "web_dev_tap.h"
#include "web_requests.h"
#include "web_tools.h"

#if FACTORY_WEB && !defined(ARDUINO)

#include "ui_define.h"
#include "ui_watch_shell.h"
#include "shell/app_host.h"
#include "core/lifecycle/open_app_lease.h"
#include "core/lifecycle/paused_services.h"
#include "core/lifecycle/refusal_switch.h"
#include "core/lifecycle/resource_counter.h"
#include "services/bluetooth/bluetooth_resource.h"
#include "services/nfc/nfc_resource.h"
#include "services/web_desktop/web_link_gate.h"
#include "services/wifi/wifi_resource.h"
#include "core/lifecycle/watch_parts.h"

#include <chrono>
#include <memory>
#include <thread>

/* The shared (resource_counter) resources whose holders the hook reports. Each counted resource
 * adds itself here; only resource_counter resources belong in this list. */
static const app_resource_t *const COUNTED_RESOURCES[] = {
    &bluetooth_stack_counted,
#if FACTORY_HAS_NFC
    &nfc_resource,
#endif
    &microphone_part.counted,
    &speaker_part.counted,
    &lora_radio_part.counted,
    NULL,
};

/* web_ui_run can time out while the UI thread is busy (the simulator's Sentinel scan sleeps on it)
 * and still run the job later: jobs here never write to the caller's stack, only to state they
 * share by value. */
template <typename T, typename Fn> static bool on_ui_thread(const std::shared_ptr<T> &state, Fn fn)
{
    return web_ui_run([state, fn] { fn(*state); });
}

/* The gates (resource_gate) whose state the hook reports, named after their runner. */
static resource_gate_t *const GATES[] = {
    &wifi_gate,
    &web_link_gate,
    NULL,
};

static void gate_json(std::string &j, const resource_gate_t *gate)
{
    web_json_str(j, gate->runner->name);
    j += ":{\"running\":";
    j += resource_gate_running(gate) ? "true" : "false";
    j += ",\"wanted\":" + tools_int(gate->wanted);
    j += ",\"required\":" + tools_int(gate->required);
    j += ",\"hushes\":" + tools_int(resource_gate_hushes(gate));
    j += "}";
}

/* The services the open app pauses. */
static std::string paused_json(void)
{
    std::string j = "[";
    const PausedServices *quiet = paused_services_of(open_app_lease_held());
    for (const ServicePause &pause : SERVICE_PAUSES) {
        if (!quiet || !quiet->services.has(pause.service)) continue;
        if (j.size() > 1) j += ",";
        web_json_str(j, pause.name);
    }
    return j + "]";
}

/* Apps whose list contradicts itself. Here, because only a whole firmware has all the lists. */
static std::string list_problems_json(void)
{
    std::string j = "[";
    for (size_t i = 0; i < app_catalog().count(); i++) {
        const AppDescription &app = *app_catalog().at(i);
        const char *problem = paused_services_problem(app.resources);
        if (!problem) continue;
        if (j.size() > 1) j += ",";
        web_json_str(j, (std::string(app.id) + ": " + problem).c_str());
    }
    return j + "]";
}

static size_t lvgl_blocks(void)
{
    lv_mem_monitor_t memory;
    lv_mem_monitor(&memory);
    return memory.used_cnt;
}

/* {"app":"BLE Scanner","held":["Bluetooth"],"holders":{"Bluetooth":1},"paused":[],"list_problems":[],
 *  "gates":{"Wi-Fi":{"running":true,"wanted":2,"required":0,"hushes":0}}} — read on the UI
 * thread, where the lease, the counters and the gates live. */
static std::string lifecycle_json(void)
{
    auto ui_part = std::make_shared<std::string>();
    const bool read = on_ui_thread(ui_part, [](std::string &j) {
        j += ",\"held\":[";
        const app_resource_t *const *held = open_app_lease_held();
        for (size_t i = 0; held && held[i]; i++) {
            if (i) j += ",";
            web_json_str(j, held[i]->name);
        }
        j += "],\"paused\":" + paused_json() + ",\"list_problems\":" + list_problems_json() + ",\"holders\":{";
        for (size_t i = 0; COUNTED_RESOURCES[i]; i++) {
            if (i) j += ",";
            web_json_str(j, COUNTED_RESOURCES[i]->name);
            j += ":" + tools_int(resource_counter_holders(COUNTED_RESOURCES[i]));
        }
        j += "},\"gates\":{";
        for (size_t i = 0; GATES[i]; i++) {
            if (i) j += ",";
            gate_json(j, GATES[i]);
        }
        j += "},\"wifi_switch\":";
        j += wifi_switch_is_on() ? "true" : "false";
        j += ",\"message_open\":";
        j += ui_msg_is_open() ? "true" : "false";
        j += ",\"lvgl_blocks\":" + tools_int(lvgl_blocks());
    });
    std::string j = "{\"app\":";
    web_json_str(j, web_hw_current_app());
    if (read) j += *ui_part;
    return j + "}";
}

static void dev_launch(web_req_t *r)
{
    std::string body, name;
    if (!tools_read_json(r, body, 256)) return;
    if (!web_json_get_str(body, "name", name) || name.empty()) {
        web_resp_error(r, 400, "bad_request", "name: an app's id or name");
        return;
    }
    auto known = std::make_shared<bool>(false);
    on_ui_thread(known, [name](bool &found) {
        found = app_catalog_find(name.c_str()) != NULL;
    });
    if (!*known) {
        web_resp_error(r, 404, "not_found", "no app with that name");
        return;
    }
    web_dev_tap_wait_until_ready();
    web_ui_run([name] { web_dev_tap_open(name.c_str()); });
    web_resp_json(r, 200, lifecycle_json());
}

/* An old app only ends in its own back handler, which the back swipe calls. */
static void dev_close(web_req_t *r)
{
    auto closes = std::make_shared<bool>(false);
    on_ui_thread(closes, [](bool &asked) {
        const AppDescription *app = ui_app_host().current_app();
        asked = app && app->frame != AppFrame::OldApp;
        if (asked) ui_app_host().close();
    });
    if (*closes) web_resp_ok(r);
    else web_resp_error(r, 409, "conflict", "no app is open that can be closed from outside");
}

static void dev_wifi_switch(web_req_t *r)
{
    std::string body;
    bool on = true;
    if (!tools_read_json(r, body, 256)) return;
    if (!web_json_get_bool(body, "on", &on)) {
        web_resp_error(r, 400, "bad_request", "on: true or false");
        return;
    }
    web_ui_run([on] {                   /* by value: a late run must not touch this frame */
        if (on) wifi_switch_turn_on();
        else wifi_switch_turn_off();
    });
    web_resp_json(r, 200, lifecycle_json());
}

static void dev_refuse(web_req_t *r)
{
    std::string body, resource;
    if (!tools_read_json(r, body, 256)) return;
    if (!web_json_get_str(body, "resource", resource) || resource.empty()) {
        web_resp_error(r, 400, "bad_request", "resource: a resource name, e.g. \"Bluetooth\"");
        return;
    }
    web_ui_run([resource] { refusal_switch_arm(resource.c_str()); });
    web_resp_ok(r);
}

/* The network link drop, on the UI thread: the timers run once each. */
static uint32_t s_network_down_ms;
static std::string s_network_emit;
static bool s_network_unasked;          /* as when nobody wants Wi-Fi any more */

static void network_back_up(lv_timer_t *timer)
{
    LV_UNUSED(timer);
    if (!web_server_link_up()) web_plat_log("[dev] the network link did not come back");
}

static void network_go_down(lv_timer_t *timer)
{
    LV_UNUSED(timer);
    resource_error_t why;
    if (s_network_unasked) {
        web_server_link_down();
    } else if (!web_server_try_link_down(&why)) {
        web_plat_log("[dev] the network link stays up: %s", why.message);
        return;
    }
    if (!s_network_emit.empty()) web_events_publish(s_network_emit.c_str(), "{}");
    lv_timer_set_repeat_count(lv_timer_create(network_back_up, s_network_down_ms, NULL), 1);
}

static void server_goes_off(lv_timer_t *timer)
{
    resource_error_t why;
    if (!web_server_turn_off(&why)) {
        web_plat_log("[dev] the server stays on: %s", why.message);
        return;
    }
    const uint32_t off_ms = (uint32_t)(uintptr_t)lv_timer_get_user_data(timer);
    lv_timer_set_repeat_count(lv_timer_create([](lv_timer_t *) { web_server_turn_on(); }, off_ms, NULL), 1);
}

static void dev_server(web_req_t *r)
{
    std::string body;
    double off_ms = 0;
    if (!tools_read_json(r, body, 256)) return;
    if (!web_json_get_num(body, "off_ms", &off_ms) || off_ms < 100 || off_ms > 10000) {
        web_resp_error(r, 400, "bad_request", "off_ms: 100-10000");
        return;
    }
    web_ui_run([off_ms] {
        /* After this answer has gone out: the server ends every connection. */
        lv_timer_set_repeat_count(lv_timer_create(server_goes_off, 50, (void *)(uintptr_t)off_ms), 1);
    });
    web_resp_ok(r);
}

/* A request that neither reads nor writes for a while, like one that copies a large folder. */
static void dev_slow(web_req_t *r)
{
    std::string body;
    double ms = 0;
    if (!tools_read_json(r, body, 256)) return;
    if (!web_json_get_num(body, "ms", &ms) || ms < 1 || ms > 10000) {
        web_resp_error(r, 400, "bad_request", "ms: 1-10000");
        return;
    }
    std::this_thread::sleep_for(std::chrono::milliseconds((int)ms));
    web_resp_ok(r);
}

static void dev_network(web_req_t *r)
{
    std::string body, emit;
    double down_ms = 0;
    bool unasked = false;
    if (!tools_read_json(r, body, 256)) return;
    if (!web_json_get_num(body, "down_ms", &down_ms) || down_ms < 100 || down_ms > 10000) {
        web_resp_error(r, 400, "bad_request", "down_ms: 100-10000");
        return;
    }
    web_json_get_str(body, "emit", emit);
    web_json_get_bool(body, "unasked", &unasked);
    web_ui_run([down_ms, emit, unasked] {       /* by value: a late run must not touch this frame */
        s_network_down_ms = (uint32_t)down_ms;
        s_network_emit = emit;
        s_network_unasked = unasked;
        /* After this answer has gone out: the drop closes every connection. */
        lv_timer_set_repeat_count(lv_timer_create(network_go_down, 50, NULL), 1);
    });
    web_resp_ok(r);
}

bool web_lifecycle_dev_handle(web_req_t *r)
{
    if (tools_is(r, "GET", "/api/_dev/resources")) return web_resp_json(r, 200, lifecycle_json()), true;
    if (tools_is(r, "POST", "/api/_dev/launch")) return dev_launch(r), true;
    if (tools_is(r, "POST", "/api/_dev/close")) return dev_close(r), true;
    if (tools_is(r, "POST", "/api/_dev/refuse")) return dev_refuse(r), true;
    if (tools_is(r, "POST", "/api/_dev/wifi-switch")) return dev_wifi_switch(r), true;
    if (tools_is(r, "POST", "/api/_dev/network")) return dev_network(r), true;
    if (tools_is(r, "POST", "/api/_dev/server")) return dev_server(r), true;
    if (tools_is(r, "POST", "/api/_dev/slow")) return dev_slow(r), true;
    return false;
}

#endif /* FACTORY_WEB && !ARDUINO */
