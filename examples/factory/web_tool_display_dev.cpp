/**
 * @file  web_tool_display_dev.cpp
 * @brief Simulator only: GET /api/_dev/display says what the backlight of a watch would do now, POST /api/_dev/button
 *        presses the button that a watch has beside Power, and POST /api/_dev/swipe moves a finger that does not go straight
 *        (docs/web-api.md, Test hooks). Never built for the watch.
 */
#include "web_tools.h"

#if FACTORY_WEB && !defined(ARDUINO)

#include "wiring/dark_display_wiring.h"
#include "services/buttons/buttons.h"
#include "services/display/display.h"

void web_screen_bent_swipe(lv_point_t from, lv_point_t via, uint16_t rest_ms, lv_point_t to);     /* web_screen.cpp */

static const char *json(bool value) { return value ? "true" : "false"; }

static void press_button(web_req_t *r)
{
    std::string body, press;
    if (!web_read_body(r, body, 64)) return web_resp_error(r, 400, "bad_request", "no body");
    web_json_get_str(body, "press", press);
    static constexpr struct {
        const char *name;
        ButtonEvent_t event;
        ButtonPress press;
    } KINDS[] = { { "click", BUTTON_EVENT_CLICK, ButtonPress::Click },
                  { "double", BUTTON_EVENT_DOUBLE_CLICK, ButtonPress::DoubleClick },
                  { "long", BUTTON_EVENT_LONG_PRESSED, ButtonPress::LongPress } };
    for (const auto &kind : KINDS) {
        if (press != kind.name) continue;
        const bool is_pressed = tools_on_ui(r, [&kind] {
            hw_sim_press_button(kind.event);        /* for the old apps */
            sim_report_button(AppButton::Boot, kind.press);
        });
        if (is_pressed) web_resp_ok(r);
        return;
    }
    web_resp_error(r, 400, "bad_request", "press: click, double or long");
}

static void swipe(web_req_t *r)
{
    std::string body;
    if (!web_read_body(r, body, 256)) return web_resp_error(r, 400, "bad_request", "no body");
    lv_point_t points[3];
    const char *const names[][2] = { { "x", "y" }, { "via_x", "via_y" }, { "x2", "y2" } };
    for (int i = 0; i < 3; i++) {
        double x, y;
        if (!web_json_get_num(body, names[i][0], &x) || !web_json_get_num(body, names[i][1], &y)) {
            return web_resp_error(r, 400, "bad_request", "x, y, via_x, via_y, x2, y2");
        }
        points[i] = { (int32_t)x, (int32_t)y };
    }
    double rest_ms = 100;
    if (web_json_has(body, "rest_ms") && (!web_json_get_num(body, "rest_ms", &rest_ms) || rest_ms < 0 || rest_ms > 60000)) {
        return web_resp_error(r, 400, "bad_request", "rest_ms: 0-60000");
    }
    web_screen_bent_swipe(points[0], points[1], (uint16_t)rest_ms, points[2]);
    web_resp_ok(r);
}

static void say_display(web_req_t *r)
{
    std::string state;
    const bool is_read = tools_on_ui(r, [&] {
        state = std::string("{\"dark\":") + json(dark_display().is_dark()) +
                ",\"backlight\":" + tools_int(hw_get_disp_backlight()) +
                ",\"has_faded_in\":" + json(sim_has_dark_display_faded_in()) +
                ",\"may_go_dark\":" + json(display_may_go_dark()) + "}";
    });
    if (is_read) web_resp_json(r, 200, state);
}

bool web_display_dev_handle(web_req_t *r)
{
    if (tools_is(r, "GET", "/api/_dev/display")) return say_display(r), true;
    if (tools_is(r, "POST", "/api/_dev/button")) return press_button(r), true;
    if (tools_is(r, "POST", "/api/_dev/swipe")) return swipe(r), true;
    return false;
}

#endif /* FACTORY_WEB && !ARDUINO */
