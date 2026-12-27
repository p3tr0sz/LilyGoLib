#include "link_row.h"

#include "cards.h"
#include "made.h"
#include "tappable_row.h"
#include "theme.h"

static lv_obj_t *value_of(lv_obj_t *row) { return lv_obj_get_child(row, -1); }

lv_obj_t *ui_create_link_row(lv_obj_t *card, const char *icon, const char *title, const char *value, lv_event_cb_t cb,
                             void *user_data)
{
    lv_obj_t *const row = ui_made(ui_create_card_info(card, icon, title, nullptr));
    lv_obj_set_style_text_color(value_of(row), UI_COLOR_TEXT_SECONDARY, 0);
    lv_label_set_long_mode(value_of(row), LV_LABEL_LONG_DOT);
    ui_set_link_value(row, value);
    ui_make_row_tappable(row, cb, user_data);
    return row;
}

/* In one label: the row keeps the place of the value for it, however long the title is. */
void ui_set_link_value(lv_obj_t *row, const char *value)
{
    lv_label_set_text_fmt(value_of(row), "%s  " LV_SYMBOL_RIGHT, value ? value : "--");
}
