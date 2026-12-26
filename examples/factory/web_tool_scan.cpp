/**
 * @file      web_tool_scan.cpp
 * @brief     The Wi-Fi scan (docs/web-api.md, "Scanners"). It runs on its own task:
 *            POST starts it, the result is published when it ends and kept for GET.
 */
#include "web_tools.h"
#include "services/background_scans/background_scans.h"

#if FACTORY_WEB

#include <string.h>
#include <algorithm>
#include <mutex>

/* One scanner's state; T is the hardware's result type. */
template <typename T>
struct web_scanner_t {
    std::mutex mx;
    bool scanning = false;
    long long ts = 0;
    int seconds = 5;
    std::vector<T> found;

    /* Mark a scan as started; false when one is already running (the caller joins it). */
    bool begin(int secs)
    {
        std::lock_guard<std::mutex> lk(mx);
        if (scanning) return false;
        scanning = true;
        seconds = secs;
        return true;
    }

    void finish(std::vector<T> &v)
    {
        std::lock_guard<std::mutex> lk(mx);
        found.swap(v);
        ts = tools_epoch();
        scanning = false;
    }

    /* An app has paused the scans: the last result stays. */
    void give_up(void)
    {
        std::lock_guard<std::mutex> lk(mx);
        scanning = false;
    }

    std::string head(void)              /* call with mx held */
    {
        return std::string("{\"scanning\":") + (scanning ? "true" : "false") + ",\"ts\":" + (ts ? tools_int(ts) : "null");
    }
};

/* ---------------------------------------------------------------- Wi-Fi */

static web_scanner_t<web_hw_wifi_t> s_wifi;

static std::string wifi_json(void)
{
    std::lock_guard<std::mutex> lk(s_wifi.mx);
    std::string j = s_wifi.head() + ",\"networks\":[";
    for (size_t i = 0; i < s_wifi.found.size(); i++) {
        const web_hw_wifi_t &w = s_wifi.found[i];
        if (i) j += ",";
        j += "{\"ssid\":";
        web_json_str(j, w.ssid);
        j += ",\"bssid\":";
        web_json_str(j, w.bssid);
        j += ",\"rssi\":" + tools_int(w.rssi) + ",\"channel\":" + tools_int(w.channel) + ",\"auth\":";
        web_json_str(j, w.auth ? w.auth : "other");
        j += "}";
    }
    return j + "]}";
}

static void wifi_task(void *arg)
{
    (void)arg;
    std::vector<web_hw_wifi_t> v;
    web_hw_wifi_scan(v);
    std::sort(v.begin(), v.end(), [](const web_hw_wifi_t &a, const web_hw_wifi_t &b) { return a.rssi > b.rssi; });
    if (background_scans_are_paused()) {
        s_wifi.give_up();
    } else {
        web_plat_log("[web] Wi-Fi scan: %u networks", (unsigned)v.size());
        s_wifi.finish(v);
    }
    web_events_publish("wifi.scan", wifi_json().c_str());
}

static bool wifi_handle(web_req_t *r)
{
    if (strcmp(r->path, "/api/wifi/scan")) return false;
    if (!strcmp(r->method, "GET")) {
        web_resp_json(r, 200, wifi_json());
    } else if (!strcmp(r->method, "POST")) {
        if (tools_scans_paused(r)) return true;
        if (s_wifi.begin(0)) web_spawn(wifi_task, NULL);
        web_resp_json(r, 202, "{\"ok\":true}");
    } else {
        web_resp_error(r, 405, "bad_request", "GET or POST");
    }
    return true;
}

static const char *const WIFI_CAPS[] = { "wifi.scan", NULL };
const web_tool_t web_tool_wifi_scan = { WIFI_CAPS, wifi_handle, NULL, NULL, NULL };

#endif /* FACTORY_WEB */
