/**
 * @file  heard_device.h
 * @brief A report of the Bluetooth scanner in the words of this app.
 */
#pragma once

#include "apps/ble-scan/domain/found_device.h"
#include "services/bluetooth_scan/bluetooth_scan.h"

namespace ble_scan {

/* Runs on the Bluetooth task, so it is short and takes no memory. */
FoundDevice heard_device(const BluetoothReport &report, uint32_t now_ms, Letters letters);

}   // namespace ble_scan
