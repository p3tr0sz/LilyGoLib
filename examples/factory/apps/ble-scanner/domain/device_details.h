/**
 * @file  device_details.h
 * @brief Everything the app says about one device, line by line.
 */
#pragma once

#include "found_device.h"

namespace ble_scanner {

enum class Detail : uint8_t { Name, Address, Signal, Type, Seen, Service, MakerData, Advertisement };

struct DeviceDetails {
    static constexpr size_t COUNT = 8;              /* one for each Detail */
    typedef char Text[FoundDevice::LONGEST_NAME + 1];

    const Text &operator[](Detail detail) const { return texts[static_cast<size_t>(detail)]; }
    Text &operator[](Detail detail) { return texts[static_cast<size_t>(detail)]; }

    Text texts[COUNT];
};

/* nullptr: "--" everywhere. */
DeviceDetails details_of(const FoundDevice *device, uint32_t now_ms);

}   // namespace ble_scanner
