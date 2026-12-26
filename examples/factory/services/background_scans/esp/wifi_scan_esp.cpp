/**
 * @file  wifi_scan_esp.cpp
 * @brief Ends the scan of the Wi-Fi driver (background_scans.h).
 */
#ifdef ARDUINO

#include "services/background_scans/background_scans.h"

#include <esp_wifi.h>

void wifi_driver_scan_stop(void)
{
    esp_wifi_scan_stop();
}

#endif /* ARDUINO */
