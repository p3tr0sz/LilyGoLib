/**
 * @file  open_board_screen.h
 * @brief The screen of boards without the watch UI, opened for a test.
 */
#pragma once

#include "open_scanner_screen.h"
#include "ui_kit/tests/lvgl/board_of_test.h"

namespace ble_scan {

class OpenBoard : MadeFor<Board::S3>, public OpenScannerScreen {
public:
    explicit OpenBoard(const Scene &scene = Scene()) : OpenScannerScreen(create_board_screen, Letters::Ascii, scene) {}

    lv_obj_t *scan_button() { return control("Scan"); }
    lv_obj_t *clear_button() { return control("Clear"); }

    lv_obj_t *box() { return lv_obj_get_child(card("Nearby Devices"), -1); }
    lv_obj_t *card(const char *title) { return lv_obj_get_parent(text(title)); }

    bool lists(const char *name) { return find_text(box(), name) != nullptr; }
    /* The row of the list, not the lines about the selected device. */
    lv_obj_t *row_of(const char *name) { return lv_obj_get_parent(lv_obj_get_parent(find_text(box(), name))); }
    /* The line above the list has this text and is not hidden. */
    bool is_seen(const char *text)
    {
        lv_obj_t *line = lv_obj_get_child(card("Nearby Devices"), -2);
        return !lv_obj_has_flag(line, LV_OBJ_FLAG_HIDDEN) && std::string(lv_label_get_text(line)) == text;
    }

    bool is_marked(const char *name) { return lv_obj_get_style_border_width(row_of(name), LV_PART_MAIN) == 1; }
    std::string selected(const char *title)
    {
        lv_obj_t *label = find_text(card("Selected Device"), title);
        return lv_label_get_text(lv_obj_get_child(lv_obj_get_parent(label), -1));
    }
};

}   // namespace ble_scan
