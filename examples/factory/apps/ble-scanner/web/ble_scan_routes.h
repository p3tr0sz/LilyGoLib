/**
 * @file  ble_scan_routes.h
 * @brief The desktop's Bluetooth scan: GET and POST /api/ble/scan (docs/web-api.md, "Scanners").
 */
#pragma once

#include "web_tools.h"

#if FACTORY_WEB
extern const web_tool_t web_tool_ble_scan;
#endif
