/**
 * @file  device_table.h
 * @brief The list of devices on boards without the watch UI: a box that scrolls by itself, with rows an encoder can
 *        stop at. One row is marked, that of the selected device.
 */
#pragma once

#include "apps/ble-scan/application/scanner.h"
#include "device_picker.h"
#include "ui_kit/repeated_build.h"

namespace ble_scan {

class DeviceTable {
public:
    explicit DeviceTable(DevicePicker &picker) : picker_(picker) {}

    void build(lv_obj_t *card);

    /* The focus stays with its device. Without memory for the new rows the old ones stay. */
    void draw(const Scanner &scanner);
    void mark(const DeviceId &id);      /* and no other */

private:
    struct Row {
        lv_obj_t *widget;               /* nullptr: not in use */
        DevicePicker *picker;
        DeviceId id;
    };
    typedef std::array<Row, MOST_ROWS> Rows;

    static void tapped_cb(lv_event_t *event);
    static void focused_cb(lv_event_t *event);

    void add_rows(const Scanner &scanner);
    lv_obj_t *create_row(const FoundDevice &device, uint32_t now_ms);
    void show_more(const ShownDevices &shown);
    void delete_old_rows(uint32_t count);
    void focus(const DeviceId &id);
    void let_rows_answer();

    DevicePicker &picker_;
    RepeatedBuild build_;
    lv_obj_t *more_ = nullptr;          /* above the box: an encoder goes from row to row and never below the last */
    lv_obj_t *box_ = nullptr;
    Rows rows_[2] = {};
    Rows *listed_ = &rows_[0], *next_ = &rows_[1];      /* a drawing fills the other one: the old rows may stay */
};

}   // namespace ble_scan
