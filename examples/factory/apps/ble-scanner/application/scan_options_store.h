/**
 * @file  scan_options_store.h
 * @brief Where the options stay while the app is closed.
 */
#pragma once

#include "apps/ble-scanner/domain/scan_plan.h"

class ScanOptionsStore {
public:
    virtual ScanOptions load() const = 0;       /* the defaults, if nothing was saved */
    virtual void save(const ScanOptions &options) = 0;

protected:
    ~ScanOptionsStore() = default;
};
