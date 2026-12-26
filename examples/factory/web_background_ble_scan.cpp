/**
 * @file      web_background_ble_scan.cpp
 * @brief     The Bluetooth scan of the desktop and of Sentinel, which an app can pause (web_tools.h).
 */
#include "web_tools.h"

#if FACTORY_WEB

#include "services/background_scans/background_scans.h"

bool web_background_ble_scan(int seconds, std::vector<web_hw_ble_t> &out, bool active)
{
    out.clear();
    const BackgroundScan scan;
    if (!scan) return false;
    return web_hw_ble_scan(seconds, out, active) && !scan.is_broken_off();
}

#endif /* FACTORY_WEB */
