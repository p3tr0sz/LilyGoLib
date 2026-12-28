/**
 * @file  slider_row.h
 * @brief ui_create_card_slider() (cards.h) as it is on the watch: "60% >", and a page to set it. For the apps that are not
 *        rewritten yet; the others have LevelRow (level_row.h).
 */
#pragma once

#include <lvgl.h>
#include <stdint.h>

/* The control of the row is a slider that nobody sees: it holds the value, and tells cb with LV_EVENT_VALUE_CHANGED. */
lv_obj_t *ui_create_card_level(lv_obj_t *card, const char *icon, const char *title, int32_t min, int32_t max, int32_t val,
                               lv_event_cb_t cb);
