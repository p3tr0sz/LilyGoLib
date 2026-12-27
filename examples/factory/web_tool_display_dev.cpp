/**
 * @file  web_tool_display_dev.cpp
 * @brief Simulator only: GET /api/_dev/display says what the backlight of a watch would do now, and POST /api/_dev/button
 *        presses the button that a watch has (docs/web-api.md, Test hooks). Never built for the watch.
 */
#include "web_tools.h"

#if FACTORY_WEB && !defined(ARDUINO)

#include "dark_display_wiring.h"
#include "services/display/display.h"

static const char *json(bool value) { return value ? "true" : "false"; }

static void press_button(web_req_t *r)
{
    std::string body, press;
    if (!web_read_body(r, body, 64) || !web_json_get_str(body, "press", press) || (press != "click" && press != "long")) {
        web_resp_error(r, 400, "bad_request", "press: click or long");
        return;
    }
    const ButtonEvent_t event = press == "click" ? BUTTON_EVENT_CLICK : BUTTON_EVENT_LONG_PRESSED;
    if (tools_on_ui(r, [event] { hw_sim_press_button(event); })) web_resp_ok(r);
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
    return false;
}

#endif /* FACTORY_WEB && !ARDUINO */
