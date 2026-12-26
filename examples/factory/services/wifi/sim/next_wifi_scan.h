/**
 * @file  next_wifi_scan.h
 * @brief Simulator only: how the next Wi-Fi scan in the background ends (POST /api/_dev/wifi-scan). One that is stopped
 *        needs no such choice: an app that pauses the background scans does it.
 */
#pragma once

#include <cstdint>

enum class NextWifiScan : uint8_t { FindsNetworks, FindsNothing, Fails };

/* Any task. */
void sim_next_wifi_scan(NextWifiScan next);
