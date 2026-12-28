/**
 * @file      web_tools.cpp
 * @brief     Tools registry (web_tools.h): which tools this board has, their capabilities,
 *            routing to them, the timer that drives them, and the helpers they share.
 */
#include "web_tools.h"

#if FACTORY_WEB

#include "apps/ble-scan/web/ble_scan_routes.h"
#include "apps/monitor/web/memory_routes.h"
#include "ui_define.h"
#include "core/app/app_past_names.h"
#include "core/lifecycle/open_app_lease.h"
#include "services/background_scans/background_scans.h"
#include "shell/app_catalog.h"
#include <lvgl.h>
#include <string.h>
#include <stdio.h>
#include <time.h>
#include <math.h>
#include <mutex>

#define TOOLS_TICK_MS 50

/* The tools this board has. A tool left out here has no routes (404) and no capability. */
static const web_tool_t *const TOOLS[] = {
    &web_tool_monitor,
    &web_tool_memory,
    &web_tool_notify,
#if FACTORY_HAS_MOTION_SENSOR
    &web_tool_sensors,
#endif
#if FACTORY_HAS_GPS
    &web_tool_gnss,
#endif
#if FACTORY_HAS_RADIO
    &web_tool_lora,
#endif
#if FACTORY_HAS_NFC
    &web_tool_nfc,
#endif
#if FACTORY_HAS_MICROPHONE
    &web_tool_recorder,
#endif
#if FACTORY_HAS_AUDIO_OUT
    &web_tool_audio,
#endif
    &web_tool_term,
    &web_tool_script,
    &web_tool_automation,          /* headless rule engine (docs/automation-rule-engine.md) */
    &web_tool_totp,                /* RFC 6238 authenticator (docs/web-api.md, TOTP) */
#if FACTORY_HAS_GPS
    &web_tool_wardrive,            /* wardriving -> WiGLE CSV (docs/web-api.md, Wardrive) */
#endif
    &web_tool_wifi_scan,
    &web_tool_ble_scan,
    &web_tool_link,
    &web_tool_hid,
    &web_tool_net,
    &web_tool_ota,
    /* P9 — NucleoOS parity tools */
    &web_tool_sniffer,
    &web_tool_airspace,
    &web_tool_sentinel,
    &web_tool_presence,
    &web_tool_fido2,
    &web_tool_evilportal,
    &web_tool_deauthflood,
    &web_tool_beaconspam,
};

static lv_timer_t *s_timer = NULL;
static std::mutex s_app_mx;
static char s_dev_app[32] = "";         /* /api/_dev/app: an app "open" on the watch (tests) */

/* ---------------------------------------------------------------- registry */

void web_tools_caps(std::vector<const char *> &out)
{
    for (const web_tool_t *t : TOOLS) {
        for (const char *const *c = t->caps; c && *c; c++) out.push_back(*c);
    }
}

bool web_tools_handle(web_req_t *r)
{
#ifndef ARDUINO
    if (tools_is(r, "POST", "/api/_dev/app")) {         /* simulator only: see docs/web-api.md, Test hooks */
        std::string body, name;
        web_read_body(r, body, 256);
        web_json_get_str(body, "name", name);
        {
            std::lock_guard<std::mutex> lk(s_app_mx);
            snprintf(s_dev_app, sizeof(s_dev_app), "%s", name.c_str());
        }
        web_resp_ok(r);
        return true;
    }
    if (web_lifecycle_dev_handle(r)) return true;
    if (web_sample_app_dev_handle(r)) return true;
    if (web_pauses_dev_handle(r)) return true;
    if (web_parts_dev_handle(r)) return true;
    if (web_wifi_scan_dev_handle(r)) return true;
    if (web_ui_busy_dev_handle(r)) return true;
    if (web_display_dev_handle(r)) return true;
    if (web_battery_dev_handle(r)) return true;
    if (web_memory_dev_handle(r)) return true;
#endif
#if !defined(ARDUINO) || defined(LILYGO_DISP_PERF)
    if (web_soak_dev_handle(r)) return true;
#endif
    for (const web_tool_t *t : TOOLS) {
        if (t->handle(r)) return true;
    }
    return false;
}

static void tools_timer_cb(lv_timer_t *timer)
{
    LV_UNUSED(timer);
    static uint32_t last_second = 0;
    uint32_t now = lv_tick_get();
    for (const web_tool_t *t : TOOLS) {
        if (t->tick) t->tick(now);
    }
    if (now - last_second < 1000) return;
    last_second = now;
    web_workers_retry();
    for (const web_tool_t *t : TOOLS) {
        if (t->second) t->second(now);
    }
}

void web_tools_start(void)
{
    if (!s_timer) s_timer = lv_timer_create(tools_timer_cb, TOOLS_TICK_MS, NULL);
}

void web_tools_stop(void)
{
    if (s_timer) {
        lv_timer_delete(s_timer);
        s_timer = NULL;
    }
    for (const web_tool_t *t : TOOLS) {
        if (t->stop) t->stop();
    }
}

/* ---------------------------------------------------------------- who holds a tool */

static std::mutex s_wifi_mx;
static const char *s_wifi_owner = NULL;

bool tools_on_ui(web_req_t *r, std::function<void()> fn)
{
    if (web_ui_call(std::move(fn))) return true;
    web_resp_error(r, 503, "busy", "the watch is busy; try again");
    return false;
}

bool tools_wifi_claim(const char *owner, std::string &error)
{
    std::lock_guard<std::mutex> lk(s_wifi_mx);
    if (s_wifi_owner && strcmp(s_wifi_owner, owner)) {
        error = std::string("Stop ") + s_wifi_owner + " before using " + owner;
        return false;
    }
    s_wifi_owner = owner;
    return true;
}

void tools_wifi_release(const char *owner)
{
    std::lock_guard<std::mutex> lk(s_wifi_mx);
    if (s_wifi_owner && !strcmp(s_wifi_owner, owner)) s_wifi_owner = NULL;
}

const char *tools_wifi_owner(void)
{
    std::lock_guard<std::mutex> lk(s_wifi_mx);
    return s_wifi_owner;                /* the owners are string literals: safe after the unlock */
}

const char *tools_current_app(void)
{
    {
        std::lock_guard<std::mutex> lk(s_app_mx);
        if (s_dev_app[0]) return s_dev_app;
    }
    return web_hw_current_app();
}

/* A test may name an app this build does not have, by any name it ever had. */
static const char *current_app_id(void)
{
    std::lock_guard<std::mutex> lk(s_app_mx);
    if (!s_dev_app[0]) return hw_current_app_id();
    if (const AppDescription *app = app_catalog_find(s_dev_app)) return app->id;
    const char *id = app_id_of_past_name(s_dev_app);
    return id ? id : s_dev_app;
}

const char *tools_holder(const char *const *ids)
{
    const char *open = current_app_id();
    for (int i = 0; open[0] && ids[i]; i++) {
        if (!strcmp(open, ids[i])) return ids[i];
    }
    return NULL;
}

/* `app` is the name the watch shows. */
static std::string close_the_app(const std::string &app)
{
    return "Close " + app + " on the watch to use it here";
}

static void answer_close_the_app(web_req_t *r, const std::string &app)
{
    std::string extra = "\"app\":";
    web_json_str(extra, app.c_str());
    web_resp_error(r, 503, "busy", close_the_app(app).c_str(), extra.c_str());
}

bool tools_busy(web_req_t *r, const char *const *ids)
{
    if (!tools_holder(ids)) return false;
    answer_close_the_app(r, tools_current_app());
    return true;
}

/* UI thread, which writes the name. Known from the moment the app starts to open, unlike tools_current_app(). */
static std::string app_that_pauses_scans(void)
{
    return background_scans_are_paused() ? open_app_lease_app() : "";
}

bool tools_scans_paused(web_req_t *r)
{
    if (!background_scans_are_paused()) return false;
    std::string app;
    if (!tools_on_ui(r, [&] { app = app_that_pauses_scans(); })) return true;
    if (app.empty()) return false;                  /* it was refused meanwhile, or has closed */
    answer_close_the_app(r, app);
    return true;
}

std::string tools_scan_pause_reason(void)
{
    std::string app;
    if (background_scans_are_paused()) web_ui_call([&] { app = app_that_pauses_scans(); });
    return app.empty() ? "" : close_the_app(app);
}

bool tools_part_is_free(const OneOwnerPart &part, tools_part_refusal_t *refusal)
{
    if (!part.is_held_by_app()) return true;
    refusal->app = open_app_lease_app();
    return false;
}

bool tools_part_take(PartHold &hold, tools_part_refusal_t *refusal)
{
    if (hold.take(&refusal->error)) return true;
    tools_part_is_free(hold.part(), refusal);       /* names the app, if it is one */
    return false;
}

bool tools_part_busy(web_req_t *r, const tools_part_refusal_t &refusal)
{
    if (!refusal.app.empty()) answer_close_the_app(r, refusal.app);
    else if (refusal.error.message[0]) web_resp_error(r, 503, "busy", refusal.error.message);
    else return false;
    return true;
}

/* ---------------------------------------------------------------- helpers */

uint32_t tools_now_ms(void)
{
    return lv_tick_get();
}

long long tools_epoch(void)
{
    struct tm t;
    hw_get_date_time(t);
    t.tm_isdst = -1;
    return (long long)mktime(&t);
}

std::string tools_int(long long v)
{
    char b[24];
    snprintf(b, sizeof(b), "%lld", v);
    return b;
}

std::string tools_num(double v, int decimals)
{
    if (isnan(v) || isinf(v)) return "null";
    char b[48];
    snprintf(b, sizeof(b), "%.*f", decimals, v);
    return b;
}

bool tools_is(const web_req_t *r, const char *method, const char *path)
{
    return !strcmp(r->method, method) && !strcmp(r->path, path);
}

bool tools_read_json(web_req_t *r, std::string &body, size_t max)
{
    if (!web_read_body(r, body, max)) {
        web_resp_error(r, 400, "bad_request", "body too large");
        return false;
    }
    if (body.empty()) body = "{}";
    if (!web_json_is_object(body)) {
        web_resp_error(r, 400, "bad_request", "bad JSON");
        return false;
    }
    return true;
}

bool tools_resolve(web_req_t *r, const std::string &path, std::string &host, std::string *root)
{
    const int status = web_fs_resolve(path.c_str(), host, root);
    if (status == 503) web_resp_error(r, 503, "sd_missing", "SD card not mounted");
    else if (status) web_resp_error(r, 400, "bad_request", "bad path");
    return status == 0;
}

static const char B64[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

std::string tools_b64_encode(const uint8_t *d, size_t n)
{
    std::string o;
    o.reserve((n + 2) / 3 * 4);
    for (size_t i = 0; i < n; i += 3) {
        uint32_t v = (uint32_t)d[i] << 16 | (i + 1 < n ? (uint32_t)d[i + 1] << 8 : 0) | (i + 2 < n ? d[i + 2] : 0);
        o += B64[(v >> 18) & 63];
        o += B64[(v >> 12) & 63];
        o += i + 1 < n ? B64[(v >> 6) & 63] : '=';
        o += i + 2 < n ? B64[v & 63] : '=';
    }
    return o;
}

bool tools_b64_decode(const std::string &s, std::string &out)
{
    out.clear();
    uint32_t v = 0;
    int bits = 0;
    for (char c : s) {
        if (c == '=' || c == '\n' || c == '\r') continue;
        const char *p = c ? strchr(B64, c) : NULL;
        if (!p) return false;
        v = v << 6 | (uint32_t)(p - B64);
        bits += 6;
        if (bits >= 8) {
            bits -= 8;
            out += (char)((v >> bits) & 0xFF);
        }
    }
    return true;
}

#endif /* FACTORY_WEB */
