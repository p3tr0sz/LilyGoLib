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

/* The keyboard on the screen, an lv_keyboard that the app made. While it shows, the keyboard and `lift_obj`, the
 * card with the field, are above everything and not on the page. So an app hides it in its destructor too. */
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
