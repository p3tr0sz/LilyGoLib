/**
 * @file  web_tool_ui_busy_dev.cpp
 * @brief Simulator only: POST /api/_dev/ui-busy {ms} keeps the UI thread busy for that time (docs/web-api.md, Test hooks).
 *        Never built for the watch.
 */
#include "web_tools.h"

#if FACTORY_WEB && !defined(ARDUINO)

#include <chrono>
#include <thread>

bool web_ui_busy_dev_handle(web_req_t *r)
{
    if (!tools_is(r, "POST", "/api/_dev/ui-busy")) return false;
    std::string body;
    double ms = 0;
    if (!tools_read_json(r, body, 256)) return true;
    if (!web_json_get_num(body, "ms", &ms) || ms < 1 || ms > 10000) {
        web_resp_error(r, 400, "bad_request", "ms: 1-10000");
        return true;
    }
    const std::chrono::milliseconds time(static_cast<int>(ms));
    web_ui_run([time] { std::this_thread::sleep_for(time); }, 1);       /* does not wait for its end */
    web_resp_ok(r);
    return true;
}

#endif /* FACTORY_WEB && !ARDUINO */
