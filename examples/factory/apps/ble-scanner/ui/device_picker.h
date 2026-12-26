/**
 * @file  device_picker.h
 * @brief What both lists of devices have in common.
 */
#pragma once

#include "apps/ble-scanner/domain/found_device.h"

#include <lvgl.h>

namespace ble_scanner {

constexpr size_t MOST_ROWS = 24;        /* of the devices heard, the first in the order of the list */

class DevicePicker {
public:
    /* A row was tapped. The device it shows, also when the order has changed since it was drawn. */
    virtual void device_picked(const DeviceId &id, lv_obj_t *row) = 0;

protected:
    ~DevicePicker() = default;
};

/* A finger is on the screen, or a key is held. A list drawn again now would take the row away under it, and the tap
 * would be lost. */
bool is_something_pressed();

}   // namespace ble_scanner
