#include "low_battery_page.h"

#include "ui_kit/fonts.h"
#include "ui_kit/labels.h"
#include "ui_kit/made.h"
#include "ui_kit/screen_size.h"
#include "ui_kit/theme.h"
#include "ui_kit/try_build.h"

#include <cstdio>

namespace {

struct Layout {
    int32_t margin, picture_percent, button_height;
};

/* The smallest display that has it is 222 pixels high. */
Layout layout_of_board()
{
    return ui_is_small_screen() ? Layout{ 12, 50, 44 } : Layout{ 24, 100, 82 };
}

lv_obj_t *add_label(lv_obj_t *page, const char *text, const lv_font_t *font, lv_color_t color)
{
    lv_obj_t *label = ui_made(lv_label_create(page));
    lv_label_set_text(label, text);
    lv_label_set_long_mode(label, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(label, LV_PCT(100));
    lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_font(label, font, 0);
    lv_obj_set_style_text_color(label, color, 0);
    return label;
}

}   // namespace

bool LowBatteryPage::open()
{
    if (page_) return true;
    if (!ui_try_build(lv_layer_top(), [this](lv_obj_t *layer) { build(layer); })) {
        page_ = text_ = button_ = nullptr;
        return false;
    }
    stays_on_.emplace();
    lv_obj_update_layout(page_);            /* it covers what is below from now on, not from the next frame */
    take_keys();
    parts_.wake_display();                  /* first: a display that is off mutes the vibration */
    parts_.haptics.play(Haptic::Alert);
    KeyHolder::end_held_press();
    return true;
}

void LowBatteryPage::close()
{
    if (!page_) return;
    keys_.reset();
    lv_obj_delete(page_);
    page_ = text_ = button_ = nullptr;
    stays_on_.reset();
}

void LowBatteryPage::build(lv_obj_t *layer)
{
    const Layout layout = layout_of_board();
    page_ = ui_made(lv_obj_create(layer));
    lv_obj_remove_style_all(page_);
    lv_obj_set_size(page_, LV_PCT(100), LV_PCT(100));
    lv_obj_set_style_bg_color(page_, UI_COLOR_BG, 0);
    lv_obj_set_style_bg_opa(page_, LV_OPA_COVER, 0);
    lv_obj_set_style_pad_all(page_, layout.margin, 0);
    lv_obj_set_flex_flow(page_, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(page_, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_add_flag(page_, LV_OBJ_FLAG_CLICKABLE);      /* taps do not reach the app below */
    lv_obj_remove_flag(page_, LV_OBJ_FLAG_SCROLLABLE);
    add_picture();
    add_label(page_, "Battery low", ui_message_title_font(), UI_COLOR_TEXT_PRIMARY);
    text_ = add_label(page_, "", ui_message_font(), UI_COLOR_TEXT_SECONDARY);
    add_button();
}

void LowBatteryPage::add_picture()
{
    const int32_t percent = layout_of_board().picture_percent;
    lv_obj_t *picture = ui_made(lv_image_create(page_));
    lv_image_set_src(picture, &parts_.picture);
    lv_obj_set_size(picture, parts_.picture.header.w * percent / 100, parts_.picture.header.h * percent / 100);
    lv_image_set_inner_align(picture, LV_IMAGE_ALIGN_STRETCH);
}

void LowBatteryPage::add_button()
{
    button_ = ui_made(lv_button_create(page_));
    lv_group_remove_obj(button_);           /* LVGL has put it into the group of the app below */
    lv_obj_add_style(button_, ui_accent_button_style(), 0);
    lv_obj_set_size(button_, LV_PCT(100), layout_of_board().button_height);
    lv_obj_set_style_radius(button_, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_shadow_width(button_, 0, 0);
    lv_obj_set_style_bg_color(button_, UI_COLOR_ACCENT_DIM, LV_STATE_PRESSED);
    /* Dark text reads on every accent. */
    lv_obj_set_style_text_color(button_, lv_color_black(), 0);
    lv_obj_set_style_text_color(button_, lv_color_black(), LV_STATE_PRESSED);
    lv_obj_add_event_cb(button_, not_now_cb, LV_EVENT_CLICKED, this);
    lv_obj_t *word = ui_made(lv_label_create(button_));
    lv_label_set_text(word, "Not now");
    lv_obj_set_style_text_font(word, ui_body_font(), 0);
    lv_obj_center(word);
}

/* Without memory for that only a finger reaches the button. */
void LowBatteryPage::take_keys()
{
    keys_.reset();
    if (!ui_are_there_keys()) return;
    try {
        keys_.emplace();
    } catch (const std::bad_alloc &) {
        return;
    }
    lv_group_add_obj(keys_->group(), button_);
    lv_group_focus_obj(button_);
    lv_obj_add_state(button_, LV_STATE_FOCUS_KEY);
}

void LowBatteryPage::show_seconds(uint32_t seconds)
{
    char text[40];
    snprintf(text, sizeof(text), "Switching off in %u s", unsigned(seconds));
    ui_label_set_text_if_changed(text_, text);
}

void LowBatteryPage::show_waiting()
{
    ui_label_set_text_if_changed(text_, "Switching off when the file is saved");
}

void LowBatteryPage::stay_on_top()
{
    if (lv_obj_get_child(lv_layer_top(), -1) == page_) return;
    lv_obj_move_foreground(page_);
    take_keys();
    KeyHolder::end_held_press();
}

void LowBatteryPage::not_now_cb(lv_event_t *event)
{
    LowBatteryPage &self = *static_cast<LowBatteryPage *>(lv_event_get_user_data(event));
    self.close();
    self.parts_.not_now();
}
