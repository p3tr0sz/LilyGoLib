/**
 * @file  keyboard.h
 * @brief Typing into a text field: the keys of a board that has some, or a keyboard on the screen.
 */
#pragma once

#include <lvgl.h>
#include <stdint.h>

/* The keys of the board. On a board without any, both do nothing. */
void enable_keyboard();
void disable_keyboard();

/* The keyboard on the screen, an lv_keyboard that the app made on its page. While it shows, the keyboard and
 * `lift_obj`, the card with the field, are above everything on LVGL's top layer. Hiding puts the card back, and the
 * keyboard stays there, hidden. Both go with the parent they were made on, whether the keyboard shows or not, so an
 * app has nothing to do for them when it closes. But lv_obj_clean(parent) leaves them, as they are not in it while
 * they are above everything: hide the keyboard first. Deleting the field does not hide the keyboard, its keys only do
 * nothing then. */
typedef struct {
    lv_obj_t *lifted_obj;
    lv_obj_t *original_parent;
    int32_t original_index;
} ui_soft_keyboard_lift_t;
bool ui_soft_keyboard_should_open(void);        /* false: the board has keys, or no touch */
void ui_soft_keyboard_show(lv_obj_t *keyboard, lv_obj_t *textarea,
                           lv_obj_t *lift_obj, ui_soft_keyboard_lift_t *lift);
void ui_soft_keyboard_hide(lv_obj_t *keyboard, ui_soft_keyboard_lift_t *lift);
void ui_soft_keyboard_restore(ui_soft_keyboard_lift_t *lift);       /* only puts `lift_obj` back */
