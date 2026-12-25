#if defined(LVGL_HOST_TEST)
/* The shared cards without their looks, and keys that only remember whether they are on. */
#include "plain_widgets.h"

#include "ui_kit/cards.h"
#include "ui_kit/keyboard.h"
#include "ui_kit/theme.h"

uint32_t ui_active_accent = 0x00D4AA;
uint32_t ui_active_card_bg = 0x1A1A1A;

static bool s_are_keys_on = false;

bool are_keys_on()
{
    return s_are_keys_on;
}

void enable_keys()
{
    s_are_keys_on = true;
}

void enable_keyboard()
{
    s_are_keys_on = true;
}

void disable_keyboard()
{
    s_are_keys_on = false;
}

lv_obj_t *ui_create_card(lv_obj_t *parent, const char *title)
{
    lv_obj_t *card = lv_obj_create(parent);
    if (title) lv_label_set_text(lv_label_create(card), title);
    return card;
}

lv_obj_t *ui_create_card_item(lv_obj_t *card, const char *, const char *, lv_obj_t *widget)
{
    lv_obj_t *row = lv_obj_create(card);
    lv_obj_set_parent(widget, row);
    return row;
}

lv_obj_t *ui_create_card_dropdown(lv_obj_t *card, const char *icon, const char *title, const char *options,
                                  uint8_t selected, lv_event_cb_t)
{
    lv_obj_t *dropdown = lv_dropdown_create(card);
    lv_dropdown_set_options(dropdown, options);
    lv_dropdown_set_selected(dropdown, selected);
    return ui_create_card_item(card, icon, title, dropdown);
}

lv_obj_t *ui_create_card_picker(lv_obj_t *card, const char *icon, const char *title, const char *options,
                                uint8_t selected, lv_event_cb_t callback)
{
    return ui_create_card_dropdown(card, icon, title, options, selected, callback);
}

lv_obj_t *ui_create_card_button(lv_obj_t *card, const char *icon, const char *title, const char *, lv_event_cb_t)
{
    return ui_create_card_item(card, icon, title, lv_button_create(card));
}
#endif
