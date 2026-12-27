/**
 * @file  labels.h
 * @brief The small labels of cards and pages, and texts that change while they are shown.
 */
#pragma once

#include <lvgl.h>

/* Small and grey, on one line. nullptr: LVGL has no memory. */
lv_obj_t *ui_create_caption(lv_obj_t *parent, const char *text);
/* The same in the full width, on as many lines as it needs. */
lv_obj_t *ui_create_note(lv_obj_t *parent, const char *text);

/* For text refreshed on a timer: LVGL lays a label out and draws it again even when the new text is the one it has. */
void ui_label_set_text_if_changed(lv_obj_t *label, const char *text);
