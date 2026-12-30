/**
 * @file  web_tool_battery_dev.cpp
 * @brief Simulator only: POST /api/_dev/battery says what the battery and USB read from now on and how long the low-battery
 *        warning takes, GET says what came of it (docs/web-api.md, Test hooks). Never built for the watch.
 */
#include "web_tools.h"

#if FACTORY_WEB && !defined(ARDUINO)

#include "services/power/power.h"
#include "wiring/low_battery_wiring.h"

static bool read_number(const std::string &body, const char *key, double most, uint32_t &value)
{
    double number;
    if (!web_json_has(body, key)) return true;
    if (!web_json_get_num(body, key, &number) || number < 0 || number > most) return false;
    value = (uint32_t)number;
    return true;
}

/* false: a number that is none. */
static bool read_battery_of(const std::string &body, sim_battery_t &battery)
{
    uint32_t mv = 0, usb_mv = 0;
    if (!read_number(body, "mv", UINT16_MAX, mv) || !read_number(body, "usb_mv", UINT16_MAX, usb_mv)) return false;
    battery.battery_mv = (uint16_t)mv;
    battery.usb_mv = (uint16_t)usb_mv;
    web_json_get_bool(body, "missing", &battery.is_battery_missing);
    web_json_get_bool(body, "gives_power_out", &battery.gives_power_out);
    web_json_get_bool(body, "refuse_shutdown", &battery.refuses_shutdown);
    return true;
}

static void set_battery(web_req_t *r)
{
    std::string body;
    LowBatteryTimes times;
    sim_battery_t battery = {};
    if (!web_read_body(r, body, 256) || !read_battery_of(body, battery) ||
        !read_number(body, "read_every_ms", UINT32_MAX, times.read_every_ms) ||
        !read_number(body, "countdown_ms", UINT32_MAX, times.countdown_ms) || !read_number(body, "put_off_ms", UINT32_MAX, times.put_off_ms)) {
        return web_resp_error(r, 400, "bad_request", "mv, usb_mv, read_every_ms, countdown_ms, put_off_ms: numbers from 0");
    }
    const bool starts_anew = web_json_has(body, "read_every_ms") || web_json_has(body, "countdown_ms") || web_json_has(body, "put_off_ms");
    const bool is_set = tools_on_ui(r, [&] {
        hw_sim_set_battery(battery);
        if (starts_anew) sim_set_low_battery_times(times);
    });
    if (is_set) web_resp_ok(r);
}

static const char *json(bool value) { return value ? "true" : "false"; }

static const char *name_of(RunningWork work)
{
    switch (work) {
    case RunningWork::Update: break;
    case RunningWork::Transfer: return "transfer";
    case RunningWork::Recording: return "recording";
    }
    return "update";
}

static std::string json(WorkSet running)
{
    std::string names;
    for (const RunningWork work : ALL_WORK) {
        if (running.has(work)) names += std::string(names.empty() ? "" : ",") + "\"" + name_of(work) + "\"";
    }
    return "[" + names + "]";
}

static void say_battery(web_req_t *r)
{
    std::string state;
    const bool is_read = tools_on_ui(r, [&] {
        const SimPowerEnds ends = sim_power_ends();
        state = std::string("{\"shown\":") + json(sim_is_low_battery_shown()) +
                ",\"seconds_left\":" + tools_int(sim_low_battery_seconds_left()) + ",\"shutdowns\":" + tools_int(hw_sim_shutdowns()) +
                ",\"sleeps\":" + tools_int(ends.sleeps) + ",\"restarts\":" + tools_int(ends.restarts) +
                ",\"may_go_off\":" + json(power_may_go_off()) + ",\"running\":" + json(running_work()) + "}";
    });
    if (is_read) web_resp_json(r, 200, state);
}

bool web_battery_dev_handle(web_req_t *r)
{
    if (tools_is(r, "POST", "/api/_dev/battery")) return set_battery(r), true;
    if (tools_is(r, "GET", "/api/_dev/battery")) return say_battery(r), true;
    return false;
}

#endif /* FACTORY_WEB && !ARDUINO */
