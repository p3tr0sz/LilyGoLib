/**
 * @file  shown_devices.h
 * @brief The devices in the order of the screen: first our own ("T-..."), then the strongest.
 */
#pragma once

#include "found_device.h"

namespace ble_scanner {

enum class Show : uint8_t { AllDevices, NamedOnly };

struct ShownDevices {
    const FoundDevice *find(const DeviceId &id) const;      /* nullptr: not shown */

    const FoundDevice *devices = nullptr;
    size_t count = 0;
    size_t all_count = 0;                                   /* before Show left some out */
    size_t named_count = 0;
};

/* Sorts and shortens `devices` itself, and points into it. */
ShownDevices shown_devices(FoundDevice *devices, size_t count, Show show);

}   // namespace ble_scanner
