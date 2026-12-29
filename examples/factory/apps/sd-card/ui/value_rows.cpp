#include "value_rows.h"

#include "ui_kit/cards.h"
#include "ui_kit/labels.h"
#include "ui_kit/made.h"

namespace sd_card {

static void show_row(lv_obj_t *row)
{
    if (lv_obj_has_flag(row, LV_OBJ_FLAG_HIDDEN)) ui_card_row_set_hidden(row, false);
}

void hide_row(lv_obj_t *row)
{
    if (!lv_obj_has_flag(row, LV_OBJ_FLAG_HIDDEN)) ui_card_row_set_hidden(row, true);
}

void show_value(lv_obj_t *row, const char *text)
{
    ui_label_set_text_if_changed(ui_row_control(row), text);
    show_row(row);
}

void show_verb(lv_obj_t *button_row, const char *verb)
{
    ui_label_set_text_if_changed(lv_obj_get_child(ui_row_control(button_row), 0), verb);
    show_row(button_row);
}

lv_obj_t *add_value(lv_obj_t *card, const char *icon, const char *title)
{
    lv_obj_t *const row = ui_made(ui_create_card_info(card, icon, title, "--"));
    hide_row(row);
    return row;
}

lv_obj_t *add_button(lv_obj_t *card, const char *icon, const char *title, const char *verb, const TapHandler &on_tap)
{
    lv_obj_t *const row = ui_made(ui_create_card_button(card, icon, title, verb, nullptr));
    lv_obj_add_event_cb(ui_row_control(row), on_tap.callback, LV_EVENT_CLICKED, on_tap.user_data);
    return row;
}

}   // namespace sd_card
