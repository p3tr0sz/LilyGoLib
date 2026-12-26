/**
 * @file  look.h
 * @brief The colours and small labels of this app, the same on every board.
 */
#pragma once

#include "apps/ble-scanner/application/scan_status.h"
#include "apps/ble-scanner/domain/signal_strength.h"

#include <lvgl.h>

namespace ble_scanner {

lv_color_t color_of(SignalStrength strength);
lv_color_t color_of(Tone tone);

/* Small and grey, on one line. nullptr: LVGL has no memory. */
lv_obj_t *create_caption(lv_obj_t *parent, const char *text);
/* The same in the full width, on as many lines as it needs. */
lv_obj_t *create_note(lv_obj_t *parent, const char *text);

/* LVGL lays the label out again only when the text is another one. */
void show_text(lv_obj_t *label, const char *text);

/* At most 240 pixels wide or high. */
bool is_small_screen();

}   // namespace ble_scanner
