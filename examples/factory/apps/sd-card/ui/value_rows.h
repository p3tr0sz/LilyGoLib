/**
 * @file  value_rows.h
 * @brief Rows of the page that come and go with what is known, and its two buttons, which change their verb.
 */
#pragma once

#include <lvgl.h>

namespace sd_card {

struct TapHandler {
    lv_event_cb_t callback;
    void *user_data;
};

/* Each does something only if it changes what is there. row: as cards.h returns it. */
void show_value(lv_obj_t *row, const char *text);
void hide_row(lv_obj_t *row);
void show_verb(lv_obj_t *button_row, const char *verb);

/* Returns the row. Throws std::bad_alloc. */
lv_obj_t *add_value(lv_obj_t *card, const char *icon, const char *title);
lv_obj_t *add_button(lv_obj_t *card, const char *icon, const char *title, const char *verb, const TapHandler &on_tap);

}   // namespace sd_card
