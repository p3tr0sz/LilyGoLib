/**
 * @file  device_rows.h
 * @brief The list of devices on the watch: rows like those of other cards, in a page that scrolls as a whole.
 */
#pragma once

#include "apps/ble-scanner/application/scanner.h"
#include "device_picker.h"

namespace ble_scanner {

class DeviceRows {
public:
    explicit DeviceRows(DevicePicker &picker) : picker_(picker) {}

    void build(lv_obj_t *card);     /* empty until the first draw() */
    void hide();

    void draw(const Scanner &scanner);

private:
    struct Row {
        DevicePicker *picker;
        DeviceId id;
    };

    static void tapped_cb(lv_event_t *event);

    DevicePicker &picker_;
    lv_obj_t *list_ = nullptr;
    std::array<Row, MOST_ROWS> rows_ = {};
};

}   // namespace ble_scanner
