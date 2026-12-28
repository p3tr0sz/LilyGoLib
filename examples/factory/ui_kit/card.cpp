#include "card_sizes.h"
#include "cards.h"
#include "fonts.h"
#include "theme.h"

static void add_title(lv_obj_t *card, const char *title)
{
    lv_obj_t *const label = lv_label_create(card);
    lv_label_set_text(label, title);
    lv_obj_set_style_text_color(label, UI_COLOR_TEXT_SECONDARY, 0);
    lv_obj_set_style_text_font(label, ui_caption_font(), 0);
    lv_obj_set_style_pad_bottom(label, ui_card_sizes().below_title, 0);
}

lv_obj_t *ui_create_card(lv_obj_t *parent, const char *title)
{
    lv_obj_t *const card = lv_obj_create(parent);
    lv_obj_set_size(card, LV_PCT(100), LV_SIZE_CONTENT);
    lv_obj_add_style(card, ui_card_style(), 0);
    lv_obj_set_flex_flow(card, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(card, 0, 0);
    lv_obj_set_scrollbar_mode(card, LV_SCROLLBAR_MODE_OFF);
    lv_obj_remove_flag(card, LV_OBJ_FLAG_SCROLLABLE);
    if (title) add_title(card, title);
    return card;
}
