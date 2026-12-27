/**
 * @file  watch_screen.h
 * @brief The screen of the watch: the devices come first, under one line that sums them up. The options and
 *        each device have pages of their own.
 */
#pragma once

#include "detail_rows.h"
#include "device_rows.h"
#include "scanner_controls.h"
#include "screens.h"
#include "ui_kit/sub_page.h"

namespace ble_scan {

class WatchScreen final : public AppScreen, private DevicePicker, private ScannerView {
public:
    explicit WatchScreen(const ScannerParts &parts) : scanner_(parts) {}

    void build(lv_obj_t *root) override;
    PowerListener &power() { return controls_; }

private:
    static void options_cb(lv_event_t *event);

    void build_list(lv_obj_t *root);
    void open_options(lv_obj_t *from);
    void device_picked(const DeviceId &id, lv_obj_t *row) override;
    void show_texts() override;
    void draw_list() override;
    void show_details();

    Scanner scanner_;
    DeviceRows rows_{ *this };
    ScannerControls controls_{ scanner_, *this };
    DetailRows details_;
    lv_obj_t *status_ = nullptr;
    lv_obj_t *scan_line_ = nullptr;
    SubPage sub_page_;              /* the options or a device */
    OwnedTimer timer_;
};

}   // namespace ble_scan
