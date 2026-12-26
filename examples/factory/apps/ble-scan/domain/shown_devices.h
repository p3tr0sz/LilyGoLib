/**
 * @file  shown_devices.h
 * @brief The devices in the order of the screen: first our own ("T-..."), then the strongest.
 */
#pragma once

#include "found_device.h"

namespace ble_scan {

enum class Show : uint8_t { AllDevices, NamedOnly };

struct ShownDevices {
    const FoundDevice *find(const DeviceId &id) const;      /* nullptr: not shown */

    const FoundDevice *devices = nullptr;
    size_t count = 0;
    size_t all_count = 0;                                   /* before Show left some out */
    size_t named_count = 0;
    Show show = Show::AllDevices;
};

/* Sorts and shortens `devices` itself, and points into it. */
ShownDevices shown_devices(FoundDevice *devices, size_t count, Show show);

typedef char MoreText[48];

/* For a list that ends after `rows` devices: "Only 24 of 30 devices listed.", with the filter "... 30 named devices listed.";
 * "" when all of them have a row. */
void write_more(const ShownDevices &shown, size_t rows, MoreText &text);

}   // namespace ble_scan
