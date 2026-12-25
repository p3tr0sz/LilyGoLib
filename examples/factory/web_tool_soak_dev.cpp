/**
 * @file      web_tool_soak_dev.cpp
 * @brief     Test hook that opens and closes apps over and over, for tools/soak_test.mjs (docs/web-api.md, Test
 *            hooks). Simulator and measuring builds (-D LILYGO_DISP_PERF) only.
 *
 *            POST /api/_dev/soak {apps: [names], times, open_ms} → starts; the answer is the same as GET's.
 *                                404 for an unknown name, 409 while one runs
 *                                {stop: true} → closes the open app and ends the run
 *            GET  /api/_dev/soak → {state, app, rounds_done, times, apps_done, apps, not_opened, known: [names]}
 *
 *            It runs from a timer of its own and needs no browser: apps that use Bluetooth take Wi-Fi down.
 *            What it found is in GET /api/memory.
 */
#include "web_tools.h"

#if FACTORY_WEB && (!defined(ARDUINO) || defined(LILYGO_DISP_PERF))

#include "core/memory/soak_run.h"
#include "services/memory/memory.h"
#include "ui_define.h"
#include "ui_watch_shell.h"
#include "web_dev_tap.h"

#define SOAK_POLL_MS 50

namespace {

class WatchFinger final : public SoakActions {
public:
    bool ready_for_tap() override { return web_dev_tap_ready(); }
    void open(const std::string &app) override { web_dev_tap_open(app.c_str()); }
    bool app_is_open() override { return web_hw_current_app()[0] != '\0'; }
    void close(unsigned attempt) override
    {
        web_dev_swipe_back(attempt % 2 ? WebDevSwipe::kTitleBar : WebDevSwipe::kPage);
    }
    bool memory_at_rest() override { return memory_tracking::at_rest(); }
};

}  // namespace

static WatchFinger s_finger;
static SoakRun s_run(s_finger);        /* UI thread */

static void soak_timer_cb(lv_timer_t *timer)
{
    lv_display_trigger_activity(NULL);         /* the screen going off would swallow the next swipe */
    s_run.poll(lv_tick_get());
    if (!s_run.running()) lv_timer_delete(timer);
}

static const char *state_name(SoakState state)
{
    switch (state) {
    case SoakState::kIdle: return "idle";
    case SoakState::kClearing: return "clearing";
    case SoakState::kWaiting: return "waiting";
    case SoakState::kOpened:
    case SoakState::kHolding: return "holding";
    case SoakState::kClosing: return "closing";
    case SoakState::kDone: return "done";
    case SoakState::kStopped: return "stopped";
    case SoakState::kStuck: return "stuck";
    }
    return "";
}

static std::string soak_json(void)
{
    std::string j = std::string("{\"state\":\"") + state_name(s_run.state()) + "\",\"app\":";
    web_json_str(j, s_run.app());
    j += ",\"rounds_done\":" + tools_int(s_run.rounds_done()) + ",\"times\":" + tools_int(s_run.plan().times) +
         ",\"apps_done\":" + tools_int((long long)s_run.apps_done()) +
         ",\"apps\":" + tools_int((long long)s_run.plan().apps.size()) +
         ",\"not_opened\":" + tools_int(s_run.not_opened()) + ",\"known\":[";
    for (uint32_t i = 0; i < ui_app_registry_count(); i++) {
        if (i) j += ",";
        web_json_str(j, ui_app_registry_get(i)->name);
    }
    return j + "]}";
}

static void get_soak(web_req_t *r)
{
    std::string j;
    if (tools_on_ui(r, [&] { j = soak_json(); })) web_resp_json(r, 200, j);
}

static bool read_plan(const std::string &body, SoakPlan &plan)
{
    std::string apps;
    double times = 0, open_ms = 0;
    if (!web_json_raw(body, "apps", apps) || !web_json_get_num(body, "times", &times) ||
            !web_json_get_num(body, "open_ms", &open_ms)) return false;
    if (times < 1 || times > 1000 || open_ms < 0 || open_ms > 600000) return false;
    std::vector<std::string> items;
    web_json_array_items(apps, items);
    for (const std::string &item : items) {
        std::string name;
        if (!web_json_get_str("{\"name\":" + item + "}", "name", name)) return false;
        plan.apps.push_back(name);
    }
    plan.times = (uint32_t)times;
    plan.open_ms = (uint32_t)open_ms;
    return !plan.apps.empty();
}

enum class SoakStart { kStarted, kRunning, kUnknownApp };

/* UI thread. */
static SoakStart start_soak(const SoakPlan &plan)
{
    for (const std::string &app : plan.apps) {
        if (!ui_app_registry_find(app.c_str())) return SoakStart::kUnknownApp;
    }
    if (!s_run.start(plan)) return SoakStart::kRunning;
    lv_timer_create(soak_timer_cb, SOAK_POLL_MS, NULL);
    return SoakStart::kStarted;
}

static void post_soak(web_req_t *r)
{
    std::string body;
    SoakPlan plan = {};
    if (!tools_read_json(r, body, 4096)) return;
    bool stop = false;
    if (web_json_get_bool(body, "stop", &stop) && stop) {
        if (tools_on_ui(r, [] { s_run.stop(); })) get_soak(r);
        return;
    }
    if (!read_plan(body, plan)) {
        web_resp_error(r, 400, "bad_request", "apps: names, times: 1-1000, open_ms: 0-600000");
        return;
    }
    SoakStart result = SoakStart::kRunning;
    if (!tools_on_ui(r, [&] { result = start_soak(plan); })) return;
    if (result == SoakStart::kRunning) web_resp_error(r, 409, "busy", "a soak run is going on");
    else if (result == SoakStart::kUnknownApp) web_resp_error(r, 404, "not_found", "no app with that name");
    else get_soak(r);
}

bool web_soak_dev_handle(web_req_t *r)
{
    if (tools_is(r, "POST", "/api/_dev/soak")) return post_soak(r), true;
    if (tools_is(r, "GET", "/api/_dev/soak")) return get_soak(r), true;
    return false;
}

#endif
