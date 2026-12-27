/**
 * @file  board_screen.h
 * @brief The screen of boards without the watch UI: an overview, the controls, the devices and the selected one, in
 *        four cards on one page.
 */
#pragma once

#include "detail_rows.h"
#include "device_table.h"
#include "scanner_controls.h"
#include "screens.h"

namespace ble_scan {

class BoardScreen final : public AppScreen, private DevicePicker, private ScannerView {
public:
    explicit BoardScreen(const ScannerParts &parts) : scanner_(parts) {}

    void build(lv_obj_t *root) override;
    PowerListener &power() { return controls_; }

private:
    void build_overview(lv_obj_t *root);
    void build_controls(lv_obj_t *root);
    void device_picked(const DeviceId &id, lv_obj_t *row) override;
    void show_texts() override;
    void draw_list() override;
    void show_status();
    void show_overview();
    void show_selected();

    Scanner scanner_;
    DeviceTable table_{ *this };
    ScannerControls controls_{ scanner_, *this };
    DetailRows details_;
    lv_obj_t *status_ = nullptr;
    lv_obj_t *shown_count_ = nullptr;
    lv_obj_t *all_count_ = nullptr;
    lv_obj_t *named_count_ = nullptr;
    lv_obj_t *strongest_ = nullptr;
    lv_obj_t *scan_line_ = nullptr;
    OwnedTimer timer_;
};

}   // namespace ble_scan
