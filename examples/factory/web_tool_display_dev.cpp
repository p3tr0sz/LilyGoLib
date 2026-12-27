/**
 * @file  web_tool_display_dev.cpp
 * @brief Simulator only: GET /api/_dev/display says what the backlight of a watch would do now (docs/web-api.md, Test
 *        hooks). Never built for the watch.
 */
#include "web_tools.h"

#if FACTORY_WEB && !defined(ARDUINO)

#include "dark_display_wiring.h"
#include "services/display/display.h"

static const char *json(bool value) { return value ? "true" : "false"; }

bool web_display_dev_handle(web_req_t *r)
{
    if (!tools_is(r, "GET", "/api/_dev/display")) return false;
    std::string state;
    const bool is_read = tools_on_ui(r, [&] {
        state = std::string("{\"dark\":") + json(dark_display().is_dark()) +
                ",\"backlight\":" + tools_int(hw_get_disp_backlight()) +
                ",\"has_faded_in\":" + json(sim_has_dark_display_faded_in()) +
                ",\"may_go_dark\":" + json(display_may_go_dark()) + "}";
    });
    if (is_read) web_resp_json(r, 200, state);
    return true;
}

#endif /* FACTORY_WEB && !ARDUINO */
