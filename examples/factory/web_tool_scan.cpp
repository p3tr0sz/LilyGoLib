/**
 * @file      web_tool_scan.cpp
 * @brief     The Wi-Fi scan (docs/web-api.md, "Scanners"). It runs on its own task:
 *            POST starts it, the result is published when it ends and kept for GET.
 */
#include "web_tools.h"
#include "services/wifi/background_wifi_scan.h"
#include "services/wifi/kept_wifi_scan.h"

#if FACTORY_WEB

#include <string.h>

static KeptWifiScan s_wifi;

static std::string wifi_json(void)
{
    const KeptWifiNetworks last = s_wifi.result();
    const char *outcome = wifi_scan_outcome(last.outcome);
    std::string j = std::string("{\"scanning\":") + (last.is_scanning ? "true" : "false") + ",\"outcome\":";
    if (outcome) web_json_str(j, outcome); else j += "null";
    j += ",\"ts\":" + (last.ended_at ? tools_int(last.ended_at) : std::string("null")) + ",\"networks\":[";
    bool is_first = true;
    for (const WifiNetwork &network : last.networks) {
        if (!is_first) j += ",";
        is_first = false;
        j += "{\"ssid\":";
        web_json_str(j, network.ssid);
        j += ",\"bssid\":";
        web_json_str(j, network.bssid);
        j += ",\"rssi\":" + tools_int(network.rssi) + ",\"channel\":" + tools_int(network.channel) + ",\"auth\":";
        web_json_str(j, network.auth ? network.auth : "other");
        j += "}";
    }
    return j + "]}";
}

static void log_end(WifiScanEnd end, size_t networks)
{
    switch (end) {
    case WifiScanEnd::Complete: return web_plat_log("[web] Wi-Fi scan: %u networks", (unsigned)networks);
    case WifiScanEnd::Stopped: return web_plat_log("[web] Wi-Fi scan: ended by an app on the watch");
    case WifiScanEnd::Failed: return web_plat_log("[web] Wi-Fi scan: failed");
    }
}

static void wifi_task(void *arg)
{
    (void)arg;
    std::vector<WifiNetwork> found;
    const WifiScanEnd end = background_wifi_scan(shared_wifi_scan(), found);
    log_end(end, found.size());
    s_wifi.end(end, std::move(found), tools_epoch(), tools_now_ms());
    web_events_publish("wifi.scan", wifi_json().c_str());
}

static bool wifi_handle(web_req_t *r)
{
    if (strcmp(r->path, "/api/wifi/scan")) return false;
    if (!strcmp(r->method, "GET")) {
        web_resp_json(r, 200, wifi_json());
    } else if (!strcmp(r->method, "POST")) {
        if (tools_scans_paused(r)) return true;
        if (s_wifi.begin()) web_spawn(wifi_task, NULL);
        web_resp_json(r, 202, "{\"ok\":true}");
    } else {
        web_resp_error(r, 405, "bad_request", "GET or POST");
    }
    return true;
}

static const char *const WIFI_CAPS[] = { "wifi.scan", NULL };
const web_tool_t web_tool_wifi_scan = { WIFI_CAPS, wifi_handle, NULL, NULL, NULL };

#endif /* FACTORY_WEB */
