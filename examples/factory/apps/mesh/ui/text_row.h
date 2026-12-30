/**
 * @file  text_row.h
 * @brief A row of a card in which a person types a line.
 */
#pragma once

#include "screen_keyboard.h"

#include <lvgl.h>

namespace mesh {

struct TextRow {
    const char *icon, *title;
    const char *when_empty;
    size_t most_letters;
};

/* Returns the field. `done` is called when the person has finished typing, with `user_data`. */
lv_obj_t *create_text_row(lv_obj_t *card, const TextRow &row, ScreenKeyboard &keyboard, lv_event_cb_t done, void *user_data);

}   // namespace mesh
