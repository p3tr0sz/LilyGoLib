/**
 * @file  desktop_report.h
 * @brief The desktop's last scan as the JSON of GET /api/ble/scan (docs/web-api.md, "Scanners").
 */
#pragma once

#include "services/bluetooth_scan/bluetooth_scan.h"

#include <string>

namespace ble_scan {

/* May throw std::bad_alloc. A name that is not valid UTF-8 has U+FFFD in place of each wrong byte: a browser closes
 * the WebSocket on such a byte. */
std::string desktop_report(const DesktopScanResult &result);

}   // namespace ble_scan
