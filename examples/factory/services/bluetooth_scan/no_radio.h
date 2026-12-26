/**
 * @file  no_radio.h
 * @brief For a build without Bluetooth scanning: the simulator, and boards whose NimBLE cannot do it.
 */
#pragma once

#include "scan_radio.h"

class NoRadio final : public ScanRadio {
public:
    bool is_in_this_build() const override { return false; }
    ScanStart start(uint32_t, const BluetoothScanSettings &, ScanRadioEvents &) override
    {
        return ScanStart::NotInThisBuild;
    }
    void cancel() override {}
};
