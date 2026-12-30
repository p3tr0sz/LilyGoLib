/* A row of a card with a value to read. On the watch a long one gets a line of its own (fit_beside_title.h). */
#include "cards.h"
#include "text_size.h"
#include "theme.h"

lv_obj_t *ui_create_card_info(lv_obj_t *card, const char *icon, const char *title, const char *value)
{
    lv_obj_t *const label = lv_label_create(lv_obj_create(card));       /* ui_create_card_item() takes it out of there */
    lv_label_set_text(label, value ? value : "--");
    lv_obj_set_style_text_color(label, UI_COLOR_TEXT_PRIMARY, 0);
    lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_RIGHT, 0);
    ui_use_chosen_text_size(label);
    lv_obj_set_flex_grow(label, 1);
    return ui_create_card_item(card, icon, title, label);
}
