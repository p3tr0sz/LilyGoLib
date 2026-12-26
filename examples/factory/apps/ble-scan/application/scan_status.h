/**
 * @file  scan_status.h
 * @brief The two lines about the scan: what happened last, and what the scanner does now or next.
 */
#pragma once

#include "apps/ble-scan/domain/scan_plan.h"

#include <cstddef>

namespace ble_scan {

enum class ScanStatus : uint8_t {
    Scanning,
    Found,
    NoDevices,
    OnlyUnnamed,            /* some were heard, but only named ones are shown */
    BluetoothOff,
    Unavailable,
    FailedToStart,
    Interrupted,            /* ended early, with Bluetooth still on */
    SettingsUpdated,
    IntervalUpdated,
    AutoRefreshOn,
    AutoRefreshOff,
    Ready,
    NamedOnly,
    AllDevices,
    NotInThisBuild,
    DemoScan,               /* tapped in such a build */
    DemoCleared,
};

enum class Tone : uint8_t { Quiet, Good, Warning, Error };

struct StatusLine {
    char text[48];
    Tone tone;
};

StatusLine status_line(ScanStatus status, size_t all_count, size_t named_count);

typedef char ScanLine[40];

constexpr uint32_t SCAN_MS = 4000;

void write_running(const ScanOptions &options, ScanLine &line);                         /* "4s active scan / 30s period" */
void write_retry(const ScanPlan &plan, uint32_t now_ms, ScanLine &line);                /* "Retry in 30s" */
/* "Next scan in 30s", or without a next one "4s active scan" */
void write_waiting(const ScanOptions &options, const ScanPlan &plan, uint32_t now_ms, ScanLine &line);

}   // namespace ble_scan
