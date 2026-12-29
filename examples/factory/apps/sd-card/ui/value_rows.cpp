#include "value_rows.h"

#include "ui_kit/cards.h"
#include "ui_kit/labels.h"
#include "ui_kit/made.h"

namespace sd_card {

void show_row(lv_obj_t *row)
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

lv_obj_t *add_value(lv_obj_t *card, const char *icon, const char *title)
{
    lv_obj_t *const row = ui_made(ui_create_card_info(card, icon, title, "--"));
    hide_row(row);
    return row;
}

}   // namespace sd_card
