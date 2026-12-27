/**
 * @file  wifi_scan_and_wait.h
 * @brief One Wi-Fi scan, for a task that has nothing else to do until it is over.
 */
#pragma once

#include "wifi_scan_radio.h"

/* A scan that somebody else has started already, such as the page for setting up Wi-Fi, is joined, and its result left
 * for them. `found` is empty unless the scan is complete. */
WifiScanEnd wifi_scan_and_wait(WifiScanRadio &radio, WifiScanClock &clock, std::vector<WifiNetwork> &found,
                               const WifiScanHasToEnd &has_to_end);
