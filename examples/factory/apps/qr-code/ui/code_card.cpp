#include "code_card.h"

#include "ui_kit/cards.h"
#include "ui_kit/made.h"

#include <string.h>

namespace qr_code {

void CodeCard::build(lv_obj_t *page, int32_t code_size)
{
    lv_obj_t *card = ui_made(ui_create_card(page, "Code"));
    const lv_obj_t *caption = lv_obj_get_child(card, 0);
    build_code(card, code_size);

    status_ = ui_made(lv_label_create(card));
    lv_label_set_text(status_, "Ready.");
    /* Looks like the caption, whose font and colour are not the same on every board. */
    lv_obj_set_style_text_color(status_, lv_obj_get_style_text_color(caption, LV_PART_MAIN), 0);
    lv_obj_set_style_text_font(status_, lv_obj_get_style_text_font(caption, LV_PART_MAIN), 0);
}

void CodeCard::build_code(lv_obj_t *card, int32_t size)
{
    lv_obj_t *box = ui_made(lv_obj_create(card));
    lv_obj_set_size(box, LV_PCT(100), size + 16);
    lv_obj_set_style_bg_opa(box, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(box, 0, 0);
    lv_obj_set_style_pad_all(box, 0, 0);
    lv_obj_set_flex_flow(box, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(box, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_remove_flag(box, LV_OBJ_FLAG_SCROLLABLE);

    code_ = ui_made(lv_qrcode_create(box));
    lv_qrcode_set_size(code_, size);
    lv_qrcode_set_dark_color(code_, lv_color_black());
    lv_qrcode_set_light_color(code_, lv_color_white());
    lv_qrcode_set_quiet_zone(code_, true);
    lv_obj_remove_flag(code_, LV_OBJ_FLAG_SCROLLABLE);
}

bool CodeCard::show_code(const char *text)
{
    return lv_qrcode_update(code_, text, strlen(text)) == LV_RESULT_OK;
}

void CodeCard::set_status(const char *text)
{
    lv_label_set_text(status_, text);
}

void CodeCard::set_status(const char *text, lv_color_t color)
{
    set_status(text);
    lv_obj_set_style_text_color(status_, color, 0);
}

}   // namespace qr_code
