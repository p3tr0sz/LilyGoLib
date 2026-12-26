/**
 * @file  ble_scan_routes.cpp
 * @brief GET and POST /api/ble/scan (ble_scan_routes.h). POST starts a scan on a task of its own; its result goes to
 *        every open desktop as "ble.scan", and is kept for GET.
 */
#include "ble_scan_routes.h"

#if FACTORY_WEB

#include "../application/app_id.h"
#include "../application/desktop_scan.h"
#include "core/memory/memory_room.h"

#include <new>
#include <string.h>

using ble_scan::DesktopDevice;
using ble_scan::DesktopScan;

/* Apps that need Bluetooth for themselves. */
static const char *const BLUETOOTH_APPS[] = { ble_scan::APP_ID, "ble-hid", NULL };

/* More than 64 devices with long names and data take. */
static constexpr size_t REPORT_ROOM = 64 * 1024;

/* Outlives the app: the desktop scans while no app is open, and asks for the result later. */
static DesktopScan &desktop_scan()
{
    static DesktopScan scan;
    return scan;
}

static std::vector<DesktopDevice> for_the_desktop(std::vector<web_hw_ble_t> &&heard)
{
    std::vector<DesktopDevice> found;
    found.reserve(heard.size());
    for (web_hw_ble_t &device : heard) {
        found.push_back({ std::move(device.addr), std::move(device.name), std::move(device.mfr), device.rssi,
                          device.connectable, std::move(device.services) });
    }
    return found;
}

static void publish_result()
{
    if (!memory_has_room_for(HeapToAsk::kAny, REPORT_ROOM)) return web_plat_log("[web] BLE scan: no memory for the result");
    try {
        web_events_publish("ble.scan", desktop_scan().report().c_str());
    } catch (const std::bad_alloc &) {
        web_plat_log("[web] BLE scan: no memory for the result");
    }
}

static void scan_and_keep_result()
{
    std::vector<web_hw_ble_t> heard;
    switch (web_hw_ble_scan(desktop_scan().seconds(), heard)) {
    case WebScanEnd::Heard:
        web_plat_log("[web] BLE scan: %u devices", (unsigned)heard.size());
        desktop_scan().finish(for_the_desktop(std::move(heard)), tools_epoch());
        return;
    case WebScanEnd::TakenOver:         /* what it heard until then is no full result */
    case WebScanEnd::Paused:
        web_plat_log("[web] BLE scan: ended by an app on the watch");
        desktop_scan().stop();
        return;
    case WebScanEnd::Failed:
        break;
    }
    web_plat_log("[web] BLE scan: failed");
    desktop_scan().fail();
}

/* Every way out ends the scan, or the desktop could not scan again until the watch restarts. */
static void scan_job(void *)
{
    try {
        scan_and_keep_result();
    } catch (const std::bad_alloc &) {
        web_plat_log("[web] BLE scan: no memory for the devices");
        desktop_scan().fail();
    }
    publish_result();
}

static void answer_busy(web_req_t *r)
{
    web_resp_error(r, 503, "busy", "not enough memory for the result; try again");
}

static void get_result(web_req_t *r)
{
    if (!memory_has_room_for(HeapToAsk::kAny, REPORT_ROOM)) return answer_busy(r);
    try {
        web_resp_json(r, 200, desktop_scan().report());
    } catch (const std::bad_alloc &) {
        answer_busy(r);            /* another task was faster */
    }
}

static void start_scan(web_req_t *r)
{
    std::string body;
    if (!tools_read_json(r, body)) return;
    double seconds = DesktopScan::USUAL_S;
    const bool is_given = web_json_has(body, "seconds");
    if (is_given && (!web_json_get_num(body, "seconds", &seconds) || seconds < DesktopScan::SHORTEST_S ||
                     seconds > DesktopScan::LONGEST_S)) {
        web_resp_error(r, 400, "bad_request", "seconds: 1-15");
        return;
    }
    if (tools_busy(r, BLUETOOTH_APPS) || tools_scans_paused(r)) return;
    if (desktop_scan().begin(static_cast<int>(seconds))) web_spawn(scan_job, NULL);
    web_resp_json(r, 202, "{\"ok\":true}");
}

static bool ble_scan_handle(web_req_t *r)
{
    if (strcmp(r->path, "/api/ble/scan")) return false;
    if (!strcmp(r->method, "GET")) get_result(r);
    else if (!strcmp(r->method, "POST")) start_scan(r);
    else web_resp_error(r, 405, "bad_request", "GET or POST");
    return true;
}

static const char *const BLE_SCAN_CAPS[] = { "ble.scan", NULL };
const web_tool_t web_tool_ble_scan = { BLE_SCAN_CAPS, ble_scan_handle, NULL, NULL, NULL };

#endif /* FACTORY_WEB */
