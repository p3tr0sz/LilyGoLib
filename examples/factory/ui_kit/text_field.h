/**
 * @file  text_field.h
 * @brief The look of a text field, and the keys of the board while somebody types into one.
 */
#pragma once

#include <lvgl.h>

/* Each does nothing for another kind of widget, and may be called again. */
void ui_style_textarea(lv_obj_t *textarea);
/* With the look: an encoder can go to it, and the keys are on from the press that starts typing to the one that ends it. */
void ui_prepare_textarea_for_encoder(lv_obj_t *textarea);
