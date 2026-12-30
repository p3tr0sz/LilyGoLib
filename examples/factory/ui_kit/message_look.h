/**
 * @file  message_look.h
 * @brief What a message looks like: it fills the screen of the watch, and is a card in the middle of a small one.
 */
#pragma once

#include "message_style.h"

#include <lvgl.h>

/* Once its buttons are there. */
void ui_style_message(lv_obj_t *box, lv_obj_t *title, lv_obj_t *text, MessageStyle style);
