/**
 * @file      web_tool_soak_dev.cpp
 * @brief     Test hook that opens and closes apps over and over, for tools/soak_test.mjs (docs/web-api.md, Test
 *            hooks). Simulator and measuring builds (-D LILYGO_DISP_PERF) only.
 *
 *            POST /api/_dev/soak {apps: [names], times, open_ms, settle_ms?} → starts; the answer is the same as GET's.
 *                                404 for an unknown name, 409 while one runs
 *                                {stop: true} → closes the open app and ends the run
 *            GET  /api/_dev/soak → {state, app, rounds_done, times, apps_done, apps, not_opened, plan: [names],
 *                                results: [as the apps of GET /api/memory, of this run], known: [names]}
 *
 *            It runs from a timer of its own and needs no browser: apps that use Bluetooth take Wi-Fi down.
 */
#include "web_tools.h"

#if FACTORY_WEB && (!defined(ARDUINO) || defined(LILYGO_DISP_PERF))

#include "apps/monitor/application/memory_report.h"
#include "core/memory/soak_desk.h"
#include "services/memory/memory.h"
#include "shell/app_catalog.h"
#include "ui_define.h"
#include "ui_watch_shell.h"
#include "web_dev_tap.h"

#define SOAK_POLL_MS 50

static void soak_timer_cb(lv_timer_t *timer);

namespace {

class WatchFinger final : public SoakActions, public SoakWatch {
public:
    bool ready_for_tap() override { return web_dev_tap_ready(); }
    void open(const std::string &app) override { web_dev_tap_open(app.c_str()); }
    bool app_is_open() override { return web_hw_current_app()[0] != '\0'; }
    void close(unsigned attempt) override
    {
        web_dev_swipe_back(attempt % 2 ? WebDevSwipe::kTitleBar : WebDevSwipe::kPage);
    }
    bool memory_at_rest() override { return memory_tracking::at_rest(); }
    AppRamRow ledger_row(const char *app) override { return memory_tracking::app_row(app); }

    std::vector<std::string> app_names() override
    {
        std::vector<std::string> names;
        for (size_t i = 0; i < app_catalog().count(); i++) names.push_back(app_catalog().at(i)->name);
        return names;
    }
    void keep_polling() override { lv_timer_create(soak_timer_cb, SOAK_POLL_MS, NULL); }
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

static SoakDesk desk_for(web_req_t *r)
{
    return SoakDesk(s_run, s_finger, [r](std::function<void()> job) { return tools_on_ui(r, std::move(job)); });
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

static std::string names_json(const std::vector<std::string> &names)
{
    std::string j = "[";
    for (const std::string &name : names) {
        if (j.size() > 1) j += ",";
        web_json_str(j, name.c_str());
    }
    return j + "]";
}

static std::string results_json(const std::vector<AppRamRow> &results)
{
    std::string j = "[";
    for (const AppRamRow &app : results) j += (j.size() > 1 ? "," : "") + app_ram_json(app);
    return j + "]";
}

static std::string soak_json(const SoakStatus &soak)
{
    std::string j = std::string("{\"state\":\"") + state_name(soak.state) + "\",\"app\":";
    web_json_str(j, soak.app.c_str());
    return j + ",\"rounds_done\":" + tools_int(soak.rounds_done) + ",\"times\":" + tools_int(soak.plan.times) +
           ",\"apps_done\":" + tools_int((long long)soak.apps_done) +
           ",\"apps\":" + tools_int((long long)soak.plan.apps.size()) +
           ",\"not_opened\":" + tools_int(soak.not_opened) + ",\"plan\":" + names_json(soak.plan.apps) +
           ",\"results\":" + results_json(soak.results) + ",\"known\":" + names_json(soak.known) + "}";
}

static void answer(web_req_t *r, SoakReply reply, const SoakStatus &status)
{
    switch (reply) {
    case SoakReply::kDone: web_resp_json(r, 200, soak_json(status)); break;
    case SoakReply::kRunning: web_resp_error(r, 409, "busy", "a soak run is going on"); break;
    case SoakReply::kUnknownApp: web_resp_error(r, 404, "not_found", "no app with that name"); break;
    case SoakReply::kUiBusy: break;           /* tools_on_ui() has answered */
    }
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

/* A run going on keeps its own. false: answered already. */
static bool set_settle_ms(web_req_t *r, const std::string &body)
{
    double settle_ms = 0;
    if (!web_json_has(body, "settle_ms")) return true;
    if (!web_json_get_num(body, "settle_ms", &settle_ms) || settle_ms < 0 || settle_ms > 60000) {
        web_resp_error(r, 400, "bad_request", "settle_ms: 0-60000");
        return false;
    }
    return tools_on_ui(r, [settle_ms] {
        if (!s_run.running()) memory_tracking::set_settle_ms((uint32_t)settle_ms);
    });
}

static void get_soak(web_req_t *r)
{
    SoakStatus status;
    answer(r, desk_for(r).look(status), status);
}

static void post_soak(web_req_t *r)
{
    std::string body;
    SoakPlan plan = {};
    SoakStatus status;
    if (!tools_read_json(r, body, 4096)) return;
    bool stop = false;
    if (web_json_get_bool(body, "stop", &stop) && stop) {
        answer(r, desk_for(r).stop(status), status);
    } else if (read_plan(body, plan)) {
        if (set_settle_ms(r, body)) answer(r, desk_for(r).start(plan, status), status);
    } else {
        web_resp_error(r, 400, "bad_request", "apps: names, times: 1-1000, open_ms: 0-600000");
    }
}

bool web_soak_dev_handle(web_req_t *r)
{
    if (tools_is(r, "POST", "/api/_dev/soak")) return post_soak(r), true;
    if (tools_is(r, "GET", "/api/_dev/soak")) return get_soak(r), true;
    return false;
}

#endif
