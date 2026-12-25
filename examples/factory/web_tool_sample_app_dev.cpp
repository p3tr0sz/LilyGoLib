/**
 * @file  web_tool_sample_app_dev.cpp
 * @brief Simulator only: a tiny app written against the app contract, so the tests can check what no
 *        app does yet: a page drawn by the shell, back handled inside, and the order of closing. It is
 *        not in the app list; /api/_dev/sample opens it and says what happened to it.
 */
#include "web_tools.h"
#include "ui_define.h"
#include "ui_watch_shell.h"
#include "lifecycle/app_resource.h"
#include "shell/app_host.h"

#if FACTORY_WEB && !defined(ARDUINO)

#include <chrono>
#include <thread>

static std::vector<std::string> s_trace;        /* UI thread */

static void note(const char *what)
{
    s_trace.push_back(what);
}

namespace {

class SampleApp final : public AppScreen, public BackHandler {
public:
    ~SampleApp() override
    {
        open_ = nullptr;
        note("destroyed");
    }

    void build(lv_obj_t *root) override
    {
        open_ = this;
        page_ = root;
        note("build");
        lv_obj_add_event_cb(root, [](lv_event_t *) { note("page gone"); }, LV_EVENT_DELETE, NULL);
        close_button_ = lv_button_create(root);
        lv_obj_add_event_cb(close_button_, close_cb, LV_EVENT_CLICKED, NULL);
    }

    /* As if a mode were open: the first back leaves it, the second closes the app. */
    bool handle_back() override
    {
        note(is_in_mode_ ? "back handled" : "back");
        const bool was_in_mode = is_in_mode_;
        is_in_mode_ = false;
        return was_in_mode;
    }

    void push_page() { ui_push_page(page_, "Sample page"); }
    void tap_close() { lv_obj_send_event(close_button_, LV_EVENT_CLICKED, NULL); }

    static SampleApp *open_;

private:
    static void close_cb(lv_event_t *)
    {
        ui_app_host().close();
        ui_app_host().close();
        note(open_ ? "callback done" : "destroyed under its callback");
    }

    lv_obj_t *page_ = nullptr;
    lv_obj_t *close_button_ = nullptr;
    bool is_in_mode_ = true;
};

SampleApp *SampleApp::open_ = nullptr;

}   // namespace

static AppInstance create_sample(const AppContext &)
{
    auto app = std::make_unique<SampleApp>();
    AppInstance instance;
    instance.back = app.get();
    instance.screen = std::move(app);
    return instance;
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

static AppDescription sample_description()
{
    AppDescription app = {};
    app.id = "sample";
    app.name = "Sample";
    app.summary = "Only for the tests.";
    app.category = AppCategory::Tools;
    app.create = create_sample;
    app.resources = s_resources;
    return app;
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
        static const AppDescription sample = sample_description();
        s_trace.clear();
#if FACTORY_WATCH_UI
        watch_shell_launch(sample, WATCH_VIEW_FACE);
#else
        ui_launch_app(sample);
#endif
    });
}

static void answer_trace(web_req_t *r)
{
    std::vector<std::string> trace;
    if (!tools_on_ui(r, [&] { trace = s_trace; })) return;
    std::string json = "{\"trace\":[";
    for (size_t i = 0; i < trace.size(); i++) {
        if (i) json += ',';
        web_json_str(json, trace[i].c_str());
    }
    web_resp_json(r, 200, json + "]}");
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
    } else if (action == "page") {
        web_ui_run([] { if (SampleApp::open_) SampleApp::open_->push_page(); });
    } else if (action == "close") {
        web_ui_run([] { if (SampleApp::open_) SampleApp::open_->tap_close(); });
    } else {
        web_resp_error(r, 400, "bad_request", "action: open, page or close");
        return true;
    }
    answer_trace(r);
    return true;
}

#endif /* FACTORY_WEB && !ARDUINO */
