/**
 * @file  scan_and_wait.h
 * @brief A scan for a task that has nothing else to do until it is over: the desktop's scan and Sentinel.
 */
#pragma once

#include "bluetooth_scan.h"

#include <vector>

/* The last report of a device, with its bytes. */
struct StoredReport {
    static constexpr size_t MOST_BYTES = 128;       /* a classic advertisement and its answer have 62 */

    std::array<uint8_t, 6> address = {};
    uint8_t address_type = 0;
    int8_t rssi = 0;
    bool is_connectable = false;
    uint8_t length = 0;
    std::array<uint8_t, MOST_BYTES> data = {};

    Advertisement advertisement() const { return { data.data(), length }; }
};

struct ScanWaits {
    std::chrono::milliseconds for_the_scanner{ 20000 };     /* another scan runs; the longest takes 15 s */
    std::chrono::milliseconds past_the_end{ 3000 };         /* the end should have come */
};

/* Never on the UI thread. Each device once, in the order they were first heard; no more than settings.most_devices.
 * true: the scan ran, maybe not to its end, because the open app took the scanner. false: it could not start, or
 * Bluetooth was lost. */
bool scan_and_wait(BluetoothScanner &scanner, const BluetoothScanSettings &settings, std::vector<StoredReport> &found,
                   const ScanWaits &waits = {});
