/**
 * @file  web_tool_wifi_scan_dev.cpp
 * @brief Simulator only: POST /api/_dev/wifi-scan {outcome, empty?} chooses how the next Wi-Fi scan of the desktop ends
 *        (docs/web-api.md, Test hooks). Never built for the watch.
 */
#include "web_tools.h"

#if FACTORY_WEB && !defined(ARDUINO)

#include "services/wifi/sim/next_wifi_scan.h"

static bool read_choice(const std::string &body, NextWifiScan &next)
{
    std::string outcome;
    bool empty = false;
    if (!web_json_get_str(body, "outcome", outcome)) return false;
    if (web_json_has(body, "empty") && !web_json_get_bool(body, "empty", &empty)) return false;
    if (outcome == "failed") next = NextWifiScan::Fails;
    else if (outcome == "complete") next = empty ? NextWifiScan::FindsNothing : NextWifiScan::FindsNetworks;
    else return false;
    return true;
}

bool web_wifi_scan_dev_handle(web_req_t *r)
{
    if (!tools_is(r, "POST", "/api/_dev/wifi-scan")) return false;
    std::string body;
    NextWifiScan next;
    if (!tools_read_json(r, body, 256)) return true;
    if (!read_choice(body, next)) {
        web_resp_error(r, 400, "bad_request", "outcome: complete, failed; empty: true or false");
        return true;
    }
    sim_next_wifi_scan(next);
    web_resp_ok(r);
    return true;
}

#endif /* FACTORY_WEB && !ARDUINO */
