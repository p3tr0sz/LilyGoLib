#include "caption.h"

#include "ui_kit/fonts.h"

namespace display_test {

static constexpr uint32_t SHOWN_MS = 2000;

void Caption::build(lv_obj_t *root)
{
    build_box(root);
    name_ = ui_made(lv_label_create(box_));
    lv_obj_set_style_text_color(name_, lv_color_white(), 0);
    lv_obj_set_style_text_font(name_, ui_button_font(), 0);

    lv_obj_t *const gestures = ui_made(lv_label_create(box_));
    lv_label_set_text(gestures, "Tap: next  " LV_SYMBOL_BULLET "  Hold: previous\nSwipe right: exit");
    lv_obj_set_style_text_align(gestures, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_color(gestures, lv_color_hex(0xAAAAAA), 0);
    lv_obj_set_style_text_font(gestures, ui_caption_font(), 0);

    hides_ = ui_start_timer([](lv_timer_t *timer) { static_cast<Caption *>(lv_timer_get_user_data(timer))->hide(); }, SHOWN_MS, this);
    hide();
}

void Caption::build_box(lv_obj_t *root)
{
    box_ = ui_made(lv_obj_create(root));
    lv_obj_remove_style_all(box_);
    lv_obj_set_size(box_, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_align(box_, LV_ALIGN_BOTTOM_MID, 0, -24);
    lv_obj_set_style_radius(box_, 24, 0);
    lv_obj_set_style_bg_color(box_, lv_color_hex(0x181818), 0);
    lv_obj_set_style_bg_opa(box_, LV_OPA_80, 0);
    lv_obj_set_style_pad_hor(box_, 28, 0);
    lv_obj_set_style_pad_ver(box_, 14, 0);
    lv_obj_set_style_pad_row(box_, 4, 0);
    lv_obj_set_flex_flow(box_, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(box_, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_remove_flag(box_, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_remove_flag(box_, LV_OBJ_FLAG_CLICKABLE);        /* a tap on it is one on the picture */
}

bool Caption::is_shown() const { return !lv_obj_has_flag(box_, LV_OBJ_FLAG_HIDDEN); }

void Caption::show()
{
    lv_obj_remove_flag(box_, LV_OBJ_FLAG_HIDDEN);
    lv_timer_reset(hides_.get());
    lv_timer_resume(hides_.get());
}

void Caption::hide()
{
    lv_obj_add_flag(box_, LV_OBJ_FLAG_HIDDEN);
    lv_timer_pause(hides_.get());
}

void Caption::screen_off() { lv_timer_pause(hides_.get()); }

void Caption::screen_on()
{
    if (is_shown()) show();
}

}   // namespace display_test
