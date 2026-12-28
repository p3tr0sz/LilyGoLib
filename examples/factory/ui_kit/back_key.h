/**
 * @file  back_key.h
 * @brief Going back with Backspace, on a board where that is the way back (BoardInput::is_backspace_back). Nothing on another.
 */
#pragma once

#include <lvgl.h>

/* Backspace or Escape on `page`, or on LVGL's top layer, clicks `back_button`; not while another page covers it. While any
 * such page is there every Backspace arrives as Escape: it deletes no letter while it is the way back. */
void ui_add_back_key(lv_obj_t *page, lv_obj_t *back_button);

/* The same keys on any button of a message click `back_button`. */
void ui_add_message_back_key(lv_obj_t *box, lv_obj_t *back_button);
