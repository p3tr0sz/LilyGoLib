/**
 * @file  control_guards.h
 * @brief Sliders and dropdowns on a page that scrolls: an encoder can go to them, and the page stands still while they are
 *        turned or dragged. ui_create_card_item() (cards.h) does this for the controls of its rows.
 */
#pragma once

#include <lvgl.h>

/* Each does nothing for another kind of widget, and may be called again. */
void ui_prepare_slider_for_encoder(lv_obj_t *slider);
void ui_prepare_dropdown_for_encoder(lv_obj_t *dropdown);

/* Where the encoder and the keys go: to the default group, unless it is there already. For what is worked with them. */
void ui_join_default_group(lv_obj_t *control);
