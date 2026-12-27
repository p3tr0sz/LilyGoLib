/**
 * @file  device_rows.h
 * @brief The list of devices on the watch: rows like those of other cards, in a page that scrolls as a whole.
 */
#pragma once

#include "apps/ble-scan/application/scanner.h"
#include "device_picker.h"
#include "ui_kit/repeated_build.h"

namespace ble_scan {

class DeviceRows {
public:
    explicit DeviceRows(DevicePicker &picker) : picker_(picker) {}

    void build(lv_obj_t *card);     /* empty until the first draw() */
    void hide();

    /* Without memory for the new rows the old ones stay. */
    void draw(const Scanner &scanner);

private:
    struct Row {
        DevicePicker *picker;
        DeviceId id;
    };
    typedef std::array<Row, MOST_ROWS> Rows;

    static void tapped_cb(lv_event_t *event);

    void add_rows(const Scanner &scanner);

    DevicePicker &picker_;
    RepeatedBuild build_;
    lv_obj_t *list_ = nullptr;
    Rows rows_[2] = {};
    Rows *listed_ = &rows_[0], *next_ = &rows_[1];      /* a drawing fills the other one: the old rows may stay */
};

}   // namespace ble_scan
