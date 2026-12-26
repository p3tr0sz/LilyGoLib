/**
 * @file  scan_options_store.h
 * @brief Where the options stay while the app is closed and the watch is off.
 */
#pragma once

#include "apps/ble-scan/domain/scan_plan.h"

namespace ble_scan {

class ScanOptionsStore {
public:
    virtual ScanOptions load() const = 0;       /* the defaults, if nothing was saved */
    virtual void save(const ScanOptions &options) = 0;

protected:
    ~ScanOptionsStore() = default;
};

}   // namespace ble_scan
