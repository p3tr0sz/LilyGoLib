/* A row of a menu: an icon on a disc and where it leads. No arrow: a pill is plainly a button. */
#include "cards.h"
#include "fonts.h"
#include "pill_row.h"
#include "theme.h"

static void add_disc(lv_obj_t *row, const char *symbol)
{
    lv_obj_t *const disc = lv_obj_create(row);
    lv_obj_add_style(disc, ui_accent_button_style(), 0);
    lv_obj_set_size(disc, UI_PILL_ROW_DISC, UI_PILL_ROW_DISC);
    lv_obj_set_style_radius(disc, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_pad_all(disc, 0, 0);
    lv_obj_remove_flag(disc, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_remove_flag(disc, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_t *const icon = lv_label_create(disc);
    lv_label_set_text(icon, symbol);
    lv_obj_set_style_text_font(icon, ui_button_font(), 0);
    lv_obj_center(icon);
}

lv_obj_t *ui_create_menu_row(lv_obj_t *parent, const char *symbol, const char *title, lv_event_cb_t cb, void *user_data)
{
    lv_obj_t *const row = ui_create_pill_row(parent);
    if (symbol) add_disc(row, symbol);
    ui_add_pill_row_text(row, title);
    if (cb) lv_obj_add_event_cb(row, cb, LV_EVENT_CLICKED, user_data);
    return row;
}
