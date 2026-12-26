/**
 * @file  scan_and_wait.h
 * @brief A scan for a task that has nothing else to do until it is over: the desktop's scan and Sentinel.
 */
#pragma once

#include "bluetooth_scan.h"

#include <functional>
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

/* true: whoever scans has to end now. Asked on its own task about every 100 ms, while it waits for its turn too. */
typedef std::function<bool()> HasToEnd;

enum class WaitedScan : uint8_t {
    Complete,
    TakenOver,      /* by the open app, before its end: what was heard until then is there */
    Failed,         /* it could not start, was interrupted, or had to end */
};

/* Never on the UI thread. Each device once, in the order they were first heard; no more than settings.most_devices. */
WaitedScan scan_and_wait(BluetoothScanner &scanner, const BluetoothScanSettings &settings,
                         std::vector<StoredReport> &found, const ScanWaits &waits = {},
                         const HasToEnd &has_to_end = nullptr);
