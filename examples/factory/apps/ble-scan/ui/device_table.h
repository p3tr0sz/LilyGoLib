/**
 * @file  device_table.h
 * @brief The list of devices on boards without the watch UI: a box that scrolls by itself, with rows an encoder can
 *        stop at. One row is marked, that of the selected device.
 */
#pragma once

#include "apps/ble-scan/application/scanner.h"
#include "device_picker.h"

namespace ble_scan {

class DeviceTable {
public:
    explicit DeviceTable(DevicePicker &picker) : picker_(picker) {}

    void build(lv_obj_t *card);

    /* The focus stays with its device. */
    void draw(const Scanner &scanner);
    void mark(const DeviceId &id);      /* and no other */

private:
    struct Row {
        lv_obj_t *widget;               /* nullptr: not in use */
        DevicePicker *picker;
        DeviceId id;
    };

    static void tapped_cb(lv_event_t *event);
    static void focused_cb(lv_event_t *event);

    void create_rows(const Scanner &scanner);
    lv_obj_t *create_row(const FoundDevice &device, uint32_t now_ms);
    void focus(const DeviceId &id);
    void let_rows_answer();

    DevicePicker &picker_;
    lv_obj_t *more_ = nullptr;          /* above the box: an encoder goes from row to row and never below the last */
    lv_obj_t *box_ = nullptr;
    std::array<Row, MOST_ROWS> rows_ = {};
};

}   // namespace ble_scan
