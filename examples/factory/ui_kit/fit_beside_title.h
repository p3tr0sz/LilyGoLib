/**
 * @file  fit_beside_title.h
 * @brief A value in a row of the watch: beside the title while it fits there on one line, else on a line of its own below it.
 */
#pragma once

#include <lvgl.h>

/* `value` is a label in the row of a card, after the title; an arrow may follow it. It is looked at again whenever its text or
 * its room changes. */
void ui_fit_beside_title(lv_obj_t *value);
