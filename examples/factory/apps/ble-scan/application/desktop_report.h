/**
 * @file  desktop_report.h
 * @brief The desktop's last scan as the JSON of GET /api/ble/scan (docs/web-api.md, "Scanners").
 */
#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace ble_scan {

struct DesktopDevice {
    std::string address;
    std::string name;                       /* as advertised: any bytes at all */
    std::string maker_data;                 /* hex */
    int rssi = 0;
    bool is_connectable = false;
    std::vector<std::string> services;
};

enum class DesktopOutcome : uint8_t {
    None,           /* no scan has ended yet */
    Complete,       /* the result is its own, maybe without a device */
    Stopped,        /* by an app on the watch */
    Failed,
};

struct DesktopResult {
    bool is_scanning = false;
    DesktopOutcome outcome = DesktopOutcome::None;      /* of the last scan that ended */
    long long ended_at = 0;                 /* the last complete scan, UTC seconds; 0: there was none yet */
    std::vector<DesktopDevice> devices;     /* the last complete scan's */
};

/* May throw std::bad_alloc. A name that is not valid UTF-8 has U+FFFD in place of each wrong byte: a browser closes
 * the WebSocket on such a byte. */
std::string desktop_report(const DesktopResult &result);

}   // namespace ble_scan
