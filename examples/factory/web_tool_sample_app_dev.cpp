/**
 * @file  web_tool_sample_app_dev.cpp
 * @brief Simulator only: /api/_dev/sample opens the sample app (apps/sample/), presses its buttons and
 *        says what happened to it, so the tests can check how the shell and an app close together.
 */
#include "web_tools.h"
#include "ui_define.h"
#include "ui_watch_shell.h"
#include "apps/sample/sample_app.h"
#include "core/lifecycle/app_resource.h"
#include "core/lifecycle/watch_parts.h"
#include "services/memory/memory.h"
#include "shell/app_host.h"

#if FACTORY_WEB && !defined(ARDUINO)

#include <chrono>
#include <thread>

/* All of LVGL's memory, taken away and given back. The blocks are linked through their first bytes. */
class LvglMemory {
public:
    void take()
    {
        for (size_t size = 64 * 1024; size >= sizeof(Block); size /= 2) {
            while (Block *block = static_cast<Block *>(lv_malloc(size))) {
                block->next = taken_;
                taken_ = block;
            }
        }
    }

    void give_back()
    {
        while (Block *block = taken_) {
            taken_ = block->next;
            lv_free(block);
        }
    }

private:
    struct Block {
        Block *next;
    };
    Block *taken_ = nullptr;
};

/* `what`, or a complaint when the shell should or should not hold memory for the app at that moment. */
enum class Memory { None, Held };

static const char *at_the_right_time(const char *what, Memory expected)
{
    const Memory now = memory_tracking::sim_app_blocks() > 0 ? Memory::Held : Memory::None;
    if (now == expected) return what;
    return now == Memory::Held ? "memory not freed yet" : "memory freed too early";
}

/* Used on the UI thread only, as is everything it keeps. */
class Probe final : public sample::SampleProbe {
public:
    void building(sample::SampleControls &controls) override
    {
        controls_ = &controls;
        note("build");
        /* An app may not listen for this itself: it is gone by then. */
        lv_obj_add_event_cb(lv_obj_get_child(tile(), -1), page_gone_cb, LV_EVENT_DELETE, this);
        if (is_without_memory_) memory_.take();
    }

    void destroyed() override
    {
        controls_ = nullptr;
        ui_app_host().close();          /* too late for that: it does nothing */
        note("destroyed");
        memory_.give_back();
    }

    void note(const char *what) override { trace_.push_back(what); }

    void start(bool is_without_memory)
    {
        trace_.clear();
        is_without_memory_ = is_without_memory;
    }

    sample::SampleControls *controls() const { return controls_; }
    const std::vector<std::string> &trace() const { return trace_; }

    /* What the shell shows apps on; empty when none is open. */
    static lv_obj_t *tile() { return lv_obj_get_child(main_screen, 1); }

private:
    static void page_gone_cb(lv_event_t *event)
    {
        static_cast<Probe *>(lv_event_get_user_data(event))->note(at_the_right_time("page gone", Memory::Held));
    }

    std::vector<std::string> trace_;
    sample::SampleControls *controls_ = nullptr;        /* nullptr when the app is closed */
    LvglMemory memory_;
    bool is_without_memory_ = false;
};

static Probe s_probe;

static bool acquire_sample(const app_resource_t *, resource_error_t *)
{
    s_probe.note(at_the_right_time("resource taken", Memory::None));
    return true;
}

static void release_sample(const app_resource_t *)
{
    s_probe.note(at_the_right_time("resource back", Memory::None));
}

static const app_resource_t s_resource = { "Sample", acquire_sample, release_sample, NULL };
static const app_resource_t *const s_resources[] = { &s_resource, NULL };

static AppDescription sample_on(AppFrame frame)
{
    AppDescription sample = sample_app(
        [](const AppContext &context) { return create_sample(context, s_probe); }, s_resources);
    sample.frame = frame;
    return sample;
}

/* The sample app in the place of an app that this build does not have, holding what that one declares. */
static AppDescription sample_with(const app_resource_t *const *resources)
{
    AppDescription sample = sample_on(AppFrame::TitledPage);
    sample.resources = resources;
    return sample;
}

struct Opening {
    const char *action;
    const AppDescription app;
    bool is_without_memory;
};

/* The descriptions stay where they are, because the shell uses the one of the open app. */
static const Opening *find_opening(const std::string &action)
{
    static const Opening openings[] = {
        { "open", sample_on(AppFrame::TitledPage), false },
        { "open_whole_screen", sample_on(AppFrame::WholeScreen), false },
        { "open_without_memory", sample_on(AppFrame::TitledPage), true },
        { "open_as_recorder", sample_with(recording_app_resources), false },
        { "open_as_player", sample_with(speaker_app_resources), false },
        { "open_as_mic", sample_with(listening_app_resources), false },
    };
    for (const Opening &known : openings) {
        if (action == known.action) return &known;
    }
    return nullptr;
}

static const char *work_state()
{
    const sample::SampleControls *controls = s_probe.controls();
    return controls ? controls->work_state() : "closed";
}

/* Timers left behind by an app show up here. */
static int count_timers()
{
    int count = 0;
    for (lv_timer_t *timer = lv_timer_get_next(NULL); timer; timer = lv_timer_get_next(timer)) count++;
    return count;
}

/* As a tap would: a wake ignores taps for a moment, so it waits until that has passed. */
static void open_sample(const Opening &opening)
{
#if FACTORY_WATCH_UI
    web_ui_run([] { watch_shell_wake(); });
    bool is_guarded = true;
    for (int i = 0; is_guarded && i < 40; i++) {
        web_ui_call([&] { is_guarded = watch_shell_input_guard_active(); });
        if (is_guarded) std::this_thread::sleep_for(std::chrono::milliseconds(25));
    }
#endif
    web_ui_run([&opening] {
        s_probe.start(opening.is_without_memory);
#if FACTORY_WATCH_UI
        watch_shell_launch(opening.app, WATCH_VIEW_FACE);
#else
        ui_launch_app(opening.app);
#endif
    });
}

static void answer_trace(web_req_t *r)
{
    std::vector<std::string> trace;
    std::string work;
    int timers = 0, on_tile = 0, blocks = 0;
    if (!tools_on_ui(r, [&] {
        trace = s_probe.trace();
        work = work_state();
        timers = count_timers();
        on_tile = (int)lv_obj_get_child_count(Probe::tile());
        blocks = memory_tracking::sim_app_blocks();
    })) return;
    std::string json = "{\"trace\":[";
    for (size_t i = 0; i < trace.size(); i++) {
        if (i) json += ',';
        web_json_str(json, trace[i].c_str());
    }
    json += "],\"timers\":" + tools_int(timers) + ",\"on_tile\":" + tools_int(on_tile) + ",\"blocks\":" + tools_int(blocks) +
            ",\"work\":";
    web_json_str(json, work.c_str());
    web_resp_json(r, 200, json + "}");
}

/* The second tap finds the app about to close, and changes nothing. */
static void tap_close_twice(sample::SampleControls &controls)
{
    controls.tap_close();
    controls.tap_close();
}

static const struct {
    const char *action;
    void (*run)(sample::SampleControls &controls);
} s_actions[] = {
    { "page", [](sample::SampleControls &controls) { controls.push_page(); } },
    { "field", [](sample::SampleControls &controls) { controls.enter_field(); } },
    { "work", [](sample::SampleControls &controls) { controls.start_work(); } },
    { "fail", [](sample::SampleControls &controls) { controls.start_failing_work(); } },
    { "close", tap_close_twice },
};

static bool run_action(const std::string &action)
{
    for (const auto &known : s_actions) {
        if (action != known.action) continue;
        const auto run = known.run;
        web_ui_run([run] { if (sample::SampleControls *controls = s_probe.controls()) run(*controls); });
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
    if (const Opening *opening = find_opening(action)) {
        open_sample(*opening);
    } else if (!run_action(action)) {
        web_resp_error(r, 400, "bad_request",
                       "action: open, open_whole_screen, open_without_memory, open_as_recorder, open_as_player, "
                       "open_as_mic, page, field, work, fail or close");
        return true;
    }
    answer_trace(r);
    return true;
}

#endif /* FACTORY_WEB && !ARDUINO */
