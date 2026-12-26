/**
 * @file  scan_options_store.h
 * @brief Where the options stay while the app is closed and the watch is off.
 */
#pragma once

#include "apps/ble-scan/domain/scan_plan.h"

#include <optional>

namespace ble_scan {

class ScanOptionsStore {
public:
    /* The defaults, if nothing was saved. None: there is no memory to read them, so whoever saves now may overwrite
     * something that it does not know. */
    virtual std::optional<ScanOptions> load() const = 0;
    virtual void save(const ScanOptions &options) = 0;

protected:
    ~ScanOptionsStore() = default;
};

}   // namespace ble_scan
