/**
 * @file  open_watch_screen.h
 * @brief The screen of the watch, opened for a test, and what a person does on it.
 */
#pragma once

#include "open_scanner_screen.h"
#include "ui_kit/tests/lvgl/back_button.h"

namespace ble_scan {

class OpenWatch : public OpenScannerScreen {
public:
    explicit OpenWatch(const Scene &scene = Scene()) : OpenScannerScreen(create_watch_screen, Letters::Latin, scene) {}

    lv_obj_t *scan_button() { return button("Scan now"); }
    lv_obj_t *clear_button() { return button("Clear list"); }

    void open_options()
    {
        click(lv_obj_get_parent(text("Options")));
        run(50);
    }

    /* Opens the page of the device whose row has this name. */
    void open_device(const char *name)
    {
        click(row_of(name));
        run(50);
    }

    lv_obj_t *box() { return lv_obj_get_child(lv_obj_get_parent(text("Nearby")), 2); }      /* with the rows */
    bool lists(const char *name) { return find_text(box(), name) != nullptr; }
    lv_obj_t *row_of(const char *name) { return lv_obj_get_parent(lv_obj_get_parent(text(name))); }

    /* As the back swipe does, until the page has slid away. */
    void go_back()
    {
        click(last_back_button());
        run(300);
    }

    uint32_t sub_pages() { return lv_obj_get_child_count(whole_page()) - 1; }

    bool shows_before(const char *first, const char *second)
    {
        return lv_obj_get_index(row_of(first)) < lv_obj_get_index(row_of(second));
    }
};

}   // namespace ble_scan
