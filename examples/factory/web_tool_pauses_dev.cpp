/**
 * @file      web_tool_pauses_dev.cpp
 * @brief     Simulator-only test hook for the services that pause while an app is open (docs/web-api.md, Test hooks).
 *
 *            POST /api/_dev/pauses {services: ["web_desktop", ...], open_ms, bluetooth?} → after this answer the sample
 *                                  app opens, which pauses those services and holds Bluetooth when asked to, and closes
 *                                  again after open_ms. Like a tap, and unlike /api/_dev/launch, no request waits for
 *                                  it: a pause of the web desktop would have to wait for that request
 *
 *            What happened is in GET /api/logs, also what happened while the web desktop was off the network.
 */
#include "web_dev_tap.h"

#if FACTORY_WEB && !defined(ARDUINO)

#include "apps/sample/sample_app.h"
#include "core/lifecycle/paused_services.h"
#include "services/bluetooth/bluetooth_resource.h"
#include "shell/app_host.h"
#include "ui_define.h"
#include "ui_watch_shell.h"

#include <map>
#include <memory>

namespace {

/* Nobody presses the buttons of this one. */
class SilentProbe final : public sample::SampleProbe {
public:
    void building(sample::SampleControls &) override {}
    void destroyed() override {}
    void note(const char *) override {}
};

SilentProbe s_probe;

AppInstance create_silent(const AppContext &context)
{
    return create_sample(context, s_probe);
}

/* The sample app with one choice of services. */
struct QuietApp {
    QuietApp(Services services, const app_resource_t *also_held)
        : quiet(services), resources{ &quiet.while_open, also_held, nullptr }, app(sample_app(create_silent, resources))
    {
    }

    const PausedServices quiet;
    const app_resource_t *const resources[3];
    const AppDescription app;
};

struct Request {
    Services services{ uint8_t{0} };
    bool with_bluetooth = false;
    uint32_t open_ms = 0;
};

Request s_request;          /* UI thread */

/* Kept for good: the shell uses the description of an app for as long as it is open. */
const QuietApp &app_for(const Request &request)
{
    static std::map<int, std::unique_ptr<QuietApp>> apps;
    std::unique_ptr<QuietApp> &app = apps[request.services.bits | (request.with_bluetooth ? 1 << 8 : 0)];
    if (!app) app.reset(new QuietApp(request.services, request.with_bluetooth ? &bluetooth_resource : nullptr));
    return *app;
}

void run_once(lv_timer_cb_t job, uint32_t after_ms)
{
    lv_timer_set_repeat_count(lv_timer_create(job, after_ms, NULL), 1);
}

void close_it(lv_timer_t *)
{
    ui_app_host().close();
}

void open_it(lv_timer_t *)
{
    const AppDescription &app = app_for(s_request).app;
    web_dev_tap_open(app);
    if (ui_app_host().current_app() == &app) run_once(close_it, s_request.open_ms);
}

bool add_service(Services &services, const std::string &name)
{
    for (const ServicePause &pause : SERVICE_PAUSES) {
        if (name != pause.name) continue;
        services = services | pause.service;
        return true;
    }
    return false;
}

bool read_services(const std::string &body, Services &services)
{
    std::string list;
    std::vector<std::string> items;
    if (!web_json_raw(body, "services", list)) return false;
    web_json_array_items(list, items);
    for (const std::string &item : items) {
        std::string name;
        if (!web_json_get_str("{\"name\":" + item + "}", "name", name) || !add_service(services, name)) return false;
    }
    return true;
}

void open_quiet_app(web_req_t *r)
{
    std::string body;
    Request request;
    double open_ms = 0;
    if (!tools_read_json(r, body, 256)) return;
    if (!read_services(body, request.services) || !web_json_get_num(body, "open_ms", &open_ms) || open_ms < 1 || open_ms > 10000) {
        web_resp_error(r, 400, "bad_request", "services: background_scans, audio, web_desktop, wifi; open_ms: 1-10000");
        return;
    }
    web_json_get_bool(body, "bluetooth", &request.with_bluetooth);
    request.open_ms = (uint32_t)open_ms;
    web_dev_tap_wait_until_ready();
    web_ui_run([request] {
        s_request = request;
        run_once(open_it, 50);          /* after this answer has gone out */
    });
    web_resp_ok(r);
}

}  // namespace

bool web_pauses_dev_handle(web_req_t *r)
{
    if (!tools_is(r, "POST", "/api/_dev/pauses")) return false;
    open_quiet_app(r);
    return true;
}

#endif /* FACTORY_WEB && !ARDUINO */
