/**
 * @file  web_tool_sample_app_dev.cpp
 * @brief Simulator only: /api/_dev/sample opens the sample app (apps/sample/), presses its buttons and
 *        says what happened to it, so the tests can check how the shell and an app close together.
 */
#include "web_tools.h"
#include "ui_define.h"
#include "ui_watch_shell.h"
#include "apps/sample/sample_app.h"
#include "apps/sample/ui/sample_screen.h"
#include "lifecycle/app_resource.h"

#if FACTORY_WEB && !defined(ARDUINO)

#include <chrono>
#include <thread>

static std::vector<std::string> s_trace;        /* UI thread */

static void note(const char *what)
{
    s_trace.push_back(what);
}

static bool acquire_sample(const app_resource_t *, resource_error_t *)
{
    note("resource taken");
    return true;
}

static void release_sample(const app_resource_t *)
{
    note("resource back");
}

static const app_resource_t s_resource = { "Sample", acquire_sample, release_sample, NULL };
static const app_resource_t *const s_resources[] = { &s_resource, NULL };

static const AppDescription &description()
{
    static const AppDescription sample = sample_app(note, s_resources);
    return sample;
}

static const char *work_state()
{
    const SampleScreen *screen = SampleScreen::open_one();
    return screen ? screen->work_state() : "closed";
}

/* Timers left behind by an app show up here. */
static int count_timers()
{
    int count = 0;
    for (lv_timer_t *timer = lv_timer_get_next(NULL); timer; timer = lv_timer_get_next(timer)) count++;
    return count;
}

/* As a tap would: a wake ignores taps for a moment, so it waits until that has passed. */
static void open_sample()
{
#if FACTORY_WATCH_UI
    web_ui_run([] { watch_shell_wake(); });
    bool is_guarded = true;
    for (int i = 0; is_guarded && i < 40; i++) {
        web_ui_call([&] { is_guarded = watch_shell_input_guard_active(); });
        if (is_guarded) std::this_thread::sleep_for(std::chrono::milliseconds(25));
    }
#endif
    web_ui_run([] {
        s_trace.clear();
#if FACTORY_WATCH_UI
        watch_shell_launch(description(), WATCH_VIEW_FACE);
#else
        ui_launch_app(description());
#endif
    });
}

static void answer_trace(web_req_t *r)
{
    std::vector<std::string> trace;
    std::string work;
    int timers = 0;
    if (!tools_on_ui(r, [&] { trace = s_trace; work = work_state(); timers = count_timers(); })) return;
    std::string json = "{\"trace\":[";
    for (size_t i = 0; i < trace.size(); i++) {
        if (i) json += ',';
        web_json_str(json, trace[i].c_str());
    }
    json += "],\"timers\":" + tools_int(timers) + ",\"work\":";
    web_json_str(json, work.c_str());
    web_resp_json(r, 200, json + "}");
}

static const struct {
    const char *action;
    void (SampleScreen::*press)();
} s_actions[] = {
    { "page", &SampleScreen::push_page },
    { "work", &SampleScreen::start_work },
    { "fail", &SampleScreen::start_failing_work },
    { "close", &SampleScreen::tap_close },
};

static bool run_action(const std::string &action)
{
    for (const auto &known : s_actions) {
        if (action != known.action) continue;
        const auto press = known.press;
        web_ui_run([press] { if (SampleScreen *screen = SampleScreen::open_one()) (screen->*press)(); });
        return true;
    }
    return false;
}

bool web_sample_app_dev_handle(web_req_t *r)
{
    if (tools_is(r, "GET", "/api/_dev/sample")) return answer_trace(r), true;
    if (!tools_is(r, "POST", "/api/_dev/sample")) return false;
    std::string body, action;
    if (!tools_read_json(r, body, 256)) return true;
    web_json_get_str(body, "action", action);
    if (action == "open") {
        open_sample();
    } else if (!run_action(action)) {
        web_resp_error(r, 400, "bad_request", "action: open, page, work, fail or close");
        return true;
    }
    answer_trace(r);
    return true;
}

#endif /* FACTORY_WEB && !ARDUINO */
