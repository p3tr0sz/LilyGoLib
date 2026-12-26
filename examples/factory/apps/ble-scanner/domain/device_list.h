/**
 * @file  device_list.h
 * @brief The devices heard lately, in memory the caller gives.
 *
 * Times are milliseconds of one clock that may start again at 0. A device can have been heard a moment after `now`,
 * because the Bluetooth task adds devices while the UI thread looks.
 */
#pragma once

#include "found_device.h"

namespace ble_scanner {

class DeviceList {
public:
    static constexpr size_t MOST = 48;
    static constexpr int32_t KEPT_MS = 45000;       /* after it was heard last */

    /* `places`: room for MOST devices. */
    explicit DeviceList(FoundDevice *places) : places_(places) {}

    /* Adds the device, or updates it. When all places are taken, the one heard longest ago goes, of several the
     * weakest; that can be the new one. Forgets old devices first. */
    void hear(const FoundDevice &report);

    void forget_old(uint32_t now_ms);
    void clear() { count_ = 0; }

    size_t count() const { return count_; }
    const FoundDevice *begin() const { return places_; }
    const FoundDevice *end() const { return places_ + count_; }

private:
    FoundDevice *const places_;
    size_t count_ = 0;
};

}   // namespace ble_scanner
