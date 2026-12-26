/**
 * @file  some_device.h
 * @brief Devices for the tests.
 */
#pragma once

#include "apps/ble-scan/domain/found_device.h"

namespace ble_scan {

inline FoundDevice some_device(uint8_t last_address_byte, const char *name = "", int8_t rssi = -50,
                               uint32_t heard_ms = 1000)
{
    FoundDevice device;
    device.id.address = { 0xc8, 0x2b, 0x96, 0x11, 0x04, last_address_byte };
    device.set_name(name, Letters::Latin);
    device.rssi = rssi;
    device.scans_heard_in = 1;
    device.last_heard_ms = heard_ms;
    return device;
}

}   // namespace ble_scan
