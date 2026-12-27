/**
 * @file  wifi_scan.h
 * @brief What a Wi-Fi scan in the background finds, and how it ends.
 */
#pragma once

#include <cstdint>
#include <functional>

struct WifiNetwork {
    char ssid[33];
    char bssid[18];
    int rssi, channel;
    const char *auth;           /* a constant: "open", "wpa2", ... (docs/web-api.md) */
};

enum class WifiScanEnd : uint8_t {
    Complete,                   /* maybe without a network */
    Stopped,                    /* by an app on the watch that has paused the background scans */
    Failed,                     /* it could not start, was cut off by the driver, or did not end in time */
};

/* true: whoever scans has to end now. Asked on its own task, about every 100 ms. */
typedef std::function<bool()> WifiScanHasToEnd;
