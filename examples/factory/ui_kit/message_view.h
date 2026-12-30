/**
 * @file  message_view.h
 * @brief The widgets of a message. A screen has a MessageBox (message_box.h); this is what that shows.
 */
#pragma once

#include "message_style.h"

#include <lvgl.h>

#include <cstddef>

constexpr size_t UI_ROOM_FOR_MESSAGE = 16 * 1024;

/* Over everything. It has the encoder and the keys, with the last button focused, until it is deleted with
 * lv_msgbox_close(). The person answers with a button, which gets LV_EVENT_CLICKED, or goes back, which clicks the last
 * one: with a swipe to the right, Esc or, when there is only that button, a tap beside it. There has to be one.
 * The caller adds its callbacks and then calls KeyHolder::end_held_press() (key_holder.h).
 * Throws std::bad_alloc when LVGL's memory has no block of UI_ROOM_FOR_MESSAGE left, before anything is made. */
lv_obj_t *ui_show_message(const char *title, const char *text, const char *const *buttons, size_t count,
                          MessageStyle style = MessageStyle::Usual);

/* How many messages have been shown so far. The shell lights a dark display for a new one. */
uint32_t ui_messages_shown();

/* The one with this number. */
lv_obj_t *ui_message_button(lv_obj_t *box, size_t number);
/* The label below the title. */
lv_obj_t *ui_message_text(lv_obj_t *box);

/* Going back from the message clicks `button`: the swipe on the watch, or the back key. */
void ui_enable_message_back(lv_obj_t *box, lv_obj_t *button);
