/**
 * @file  shared_widgets.h
 * @brief The shared cards, colours and keyboard switch this app uses, which have no header in ui_kit/ yet.
 *        They are defined in ui_tools.cpp and ui_watch_pages.cpp. Goes away once ui_kit/ declares them.
 */
#pragma once

#include <lvgl.h>

lv_obj_t *ui_create_card(lv_obj_t *parent, const char *title);
lv_obj_t *ui_create_card_item(lv_obj_t *card, const char *icon, const char *title, lv_obj_t *widget);

/* The last child of the row they return is the dropdown or the button itself. */
lv_obj_t *ui_create_card_picker(lv_obj_t *card, const char *icon, const char *title, const char *options,
                                uint8_t selected, lv_event_cb_t callback);
lv_obj_t *ui_create_card_dropdown(lv_obj_t *card, const char *icon, const char *title, const char *options,
                                  uint8_t selected, lv_event_cb_t callback);
lv_obj_t *ui_create_card_button(lv_obj_t *card, const char *icon, const char *title, const char *button_text,
                                lv_event_cb_t callback);

/* The keys of a board that has some; nothing happens on others. */
void enable_keyboard();
void disable_keyboard();

/* 0xRRGGBB of the theme in use. */
extern uint32_t ui_active_accent;
extern uint32_t ui_active_card_bg;
