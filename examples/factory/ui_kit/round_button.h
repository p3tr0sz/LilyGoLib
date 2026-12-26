/**
 * @file  round_button.h
 * @brief A round button for the one or two things a screen does all the time, such as start and lap of a stopwatch.
 */
#pragma once

#include <lvgl.h>

enum class RoundButton {
    Main,       /* filled with the accent, black on it */
    Quiet,      /* grey as a card, white on it */
};

/* Empty at first. A tap gives cb user_data; keys do not reach it. */
lv_obj_t *ui_create_round_button(lv_obj_t *parent, int32_t diameter, RoundButton kind, lv_event_cb_t cb, void *user_data);

/* What is on it, in its middle and in its colour: a label with a few words or an LV_SYMBOL_..., or a picture of which
 * only the alpha counts. Each returns the new widget. */
lv_obj_t *ui_add_button_text(lv_obj_t *button, const char *text, const lv_font_t *font);
lv_obj_t *ui_add_button_icon(lv_obj_t *button, const lv_image_dsc_t *icon);

/* An idle one takes no tap and is dim, with all that is on it. */
void ui_round_button_set_idle(lv_obj_t *button, bool idle);
