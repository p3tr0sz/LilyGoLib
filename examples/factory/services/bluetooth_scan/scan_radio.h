/**
 * @file  scan_radio.h
 * @brief What the shared scanner needs from the platform: esp/ and sim/ implement it.
 */
#pragma once

#include "bluetooth_scan.h"

/* Called on the Bluetooth task, with the number the scan was started with. */
class ScanRadioEvents {
public:
    virtual void radio_heard(uint32_t scan, const BluetoothReport &report) = 0;
    virtual void radio_ended(uint32_t scan, ScanEnd how) = 0;

protected:
    ~ScanRadioEvents() = default;
};

/* Only one call at a time, never on the Bluetooth task. */
class ScanRadio {
public:
    virtual bool is_in_this_build() const = 0;

    /* `events` stays there for good. */
    virtual ScanStart start(uint32_t scan, const BluetoothScanSettings &settings, ScanRadioEvents &events) = 0;

    /* Ends the scan, if it still runs, without radio_ended(). A report on its way may still come, but only with the
     * number of its own scan, never with that of the next. */
    virtual void cancel() = 0;

protected:
    ~ScanRadio() = default;
};
