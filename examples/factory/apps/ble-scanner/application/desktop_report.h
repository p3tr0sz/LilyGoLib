/**
 * @file  desktop_report.h
 * @brief The desktop's last scan as the JSON of GET /api/ble/scan (docs/web-api.md, "Scanners").
 */
#pragma once

#include <string>
#include <vector>

namespace ble_scanner {

struct DesktopDevice {
    std::string address;
    std::string name;                       /* as advertised: any bytes at all */
    std::string maker_data;                 /* hex */
    int rssi = 0;
    bool is_connectable = false;
    std::vector<std::string> services;
};

struct DesktopResult {
    bool is_scanning = false;
    long long ended_at = 0;                 /* UTC seconds; 0: there was no scan yet */
    std::vector<DesktopDevice> devices;     /* of the last scan that ended */
};

/* May throw std::bad_alloc. A name that is not valid UTF-8 has U+FFFD in place of each wrong byte: a browser closes
 * the WebSocket on such a byte. */
std::string desktop_report(const DesktopResult &result);

}   // namespace ble_scanner
