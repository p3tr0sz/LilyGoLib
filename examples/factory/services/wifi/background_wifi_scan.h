/**
 * @file  background_wifi_scan.h
 * @brief A Wi-Fi scan nobody on the watch waits for, which an app can pause (services/background_scans/).
 */
#pragma once

#include "shared_wifi_scan.h"

/* Any task but the UI thread. `found` is empty unless the scan is complete. */
WifiScanEnd background_wifi_scan(SharedWifiScan &scanner, std::vector<WifiNetwork> &found);
