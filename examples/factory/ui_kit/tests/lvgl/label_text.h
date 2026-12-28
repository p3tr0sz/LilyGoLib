/**
 * @file  label_text.h
 * @brief The text that a label was given. LVGL puts the dots of one that is too long into the text itself, so
 *        lv_label_get_text() returns "c8:2b..." then.
 */
#pragma once

#include "scripted_screen.h"

#include <string>

std::string whole_text(lv_obj_t *label);
bool ends_in_dots(lv_obj_t *label);
