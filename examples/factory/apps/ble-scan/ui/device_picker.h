/**
 * @file  device_picker.h
 * @brief What both lists of devices have in common.
 */
#pragma once

#include "apps/ble-scan/domain/found_device.h"

#include <lvgl.h>

namespace ble_scan {

constexpr size_t MOST_ROWS = 24;        /* of the devices heard, the first in the order of the list */

/* What new rows and a note take of LVGL's memory, with a margin: in the simulator a row is 2.1 KB on the watch and 2.8 KB
 * on the other boards. */
constexpr size_t room_for_rows(size_t count) { return (count + 1) * 4 * 1024; }

class DevicePicker {
public:
    /* A row was tapped. The device it shows, also when the order has changed since it was drawn. */
    virtual void device_picked(const DeviceId &id, lv_obj_t *row) = 0;

protected:
    ~DevicePicker() = default;
};

}   // namespace ble_scan
