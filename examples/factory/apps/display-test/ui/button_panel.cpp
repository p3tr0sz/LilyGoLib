#include "button_panel.h"

#include "ui_kit/fonts.h"
#include "ui_kit/made.h"

namespace display_test {

static constexpr int32_t HEIGHT = 84, WIDEST = 440;
static constexpr int32_t FROM_EDGE = 12;                /* of the display */
static constexpr int32_t PADDING = 8, BETWEEN = 6;
static constexpr int32_t BUTTON_TOP = 34, BUTTON_HEIGHT = 42;

static ButtonPanel *panel_of(lv_event_t *event) { return static_cast<ButtonPanel *>(lv_event_get_user_data(event)); }

void ButtonPanel::build(lv_obj_t *root)
{
    const int32_t screen = lv_display_get_horizontal_resolution(lv_obj_get_display(root));
    const int32_t width = screen > 480 ? WIDEST : screen - 2 * FROM_EDGE;
    box_ = ui_made(lv_obj_create(root));
    lv_obj_remove_style_all(box_);
    lv_obj_set_size(box_, width, HEIGHT);
    lv_obj_align(box_, LV_ALIGN_BOTTOM_MID, 0, -FROM_EDGE);
    lv_obj_set_style_radius(box_, 8, 0);
    lv_obj_set_style_bg_color(box_, lv_color_hex(0x181818), 0);
    lv_obj_set_style_bg_opa(box_, LV_OPA_80, 0);
    lv_obj_remove_flag(box_, LV_OBJ_FLAG_SCROLLABLE);

    name_ = ui_made(lv_label_create(box_));
    lv_obj_set_width(name_, width - 2 * PADDING);
    lv_obj_set_style_text_color(name_, lv_color_white(), 0);
    lv_obj_set_style_text_font(name_, ui_message_font(), 0);
    lv_label_set_long_mode(name_, LV_LABEL_LONG_DOT);
    lv_obj_align(name_, LV_ALIGN_TOP_LEFT, PADDING, PADDING);

    const int32_t button_width = (width - 2 * PADDING - (COUNT - 1) * BETWEEN) / COUNT;
    for (const Button which : { Previous, Next, Hide, Leave }) {
        add_button(which, PADDING + which * (button_width + BETWEEN), button_width);
    }
}

void ButtonPanel::add_button(Button which, int32_t x, int32_t width)
{
    static constexpr struct { const char *symbol; uint32_t color; } LOOKS[COUNT] = {
        { LV_SYMBOL_LEFT, 0x93C5FD }, { LV_SYMBOL_RIGHT, 0x86EFAC }, { LV_SYMBOL_EYE_CLOSE, 0xFDE68A }, { LV_SYMBOL_CLOSE, 0xFDA4AF },
    };
    lv_obj_t *const button = buttons_[which] = ui_made(lv_button_create(box_));
    lv_obj_remove_style_all(button);
    lv_obj_remove_flag(button, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_remove_flag(button, LV_OBJ_FLAG_CLICK_FOCUSABLE);
    lv_obj_set_pos(button, x, BUTTON_TOP);
    lv_obj_set_size(button, width, BUTTON_HEIGHT);
    lv_obj_set_style_radius(button, 6, 0);
    lv_obj_set_style_bg_color(button, lv_color_hex(0x303030), 0);
    lv_obj_set_style_bg_opa(button, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(button, lv_color_hex(0x505050), LV_STATE_FOCUSED);
    lv_obj_set_style_outline_width(button, 2, LV_STATE_FOCUSED);
    lv_obj_set_style_outline_pad(button, 1, LV_STATE_FOCUSED);
    lv_obj_set_style_outline_color(button, lv_color_white(), LV_STATE_FOCUSED);
    lv_obj_add_event_cb(button, clicked_cb, LV_EVENT_SHORT_CLICKED, this);
    lv_obj_add_event_cb(button, held_cb, LV_EVENT_LONG_PRESSED, this);
    lv_obj_add_event_cb(button, key_cb, LV_EVENT_KEY, this);

    lv_obj_t *const symbol = ui_made(lv_label_create(button));
    lv_label_set_text(symbol, LOOKS[which].symbol);
    lv_obj_set_style_text_font(symbol, ui_message_title_font(), 0);
    lv_obj_set_style_text_color(symbol, lv_color_hex(LOOKS[which].color), 0);
    lv_obj_center(symbol);
}

bool ButtonPanel::is_shown() const { return !lv_obj_has_flag(box_, LV_OBJ_FLAG_HIDDEN); }

void ButtonPanel::show()
{
    lv_obj_remove_flag(box_, LV_OBJ_FLAG_HIDDEN);
    lv_obj_t *const next = buttons_[Next];
    lv_group_focus_obj(next);
    if (lv_group_t *const group = static_cast<lv_group_t *>(lv_obj_get_group(next))) lv_group_set_editing(group, false);
}

/* The encoder passes over buttons that are hidden. */
void ButtonPanel::hide() { lv_obj_add_flag(box_, LV_OBJ_FLAG_HIDDEN); }

void ButtonPanel::clicked_cb(lv_event_t *event)
{
    ButtonPanel &self = *panel_of(event);
    lv_obj_t *const button = lv_event_get_current_target_obj(event);
    if (button == self.buttons_[Previous]) self.controls_.step(-1);
    else if (button == self.buttons_[Next]) self.controls_.step(1);
    else if (button == self.buttons_[Hide]) self.controls_.show_or_hide_words();
    else self.controls_.leave();
}

void ButtonPanel::held_cb(lv_event_t *event)
{
    if (is_held_by_key()) panel_of(event)->controls_.leave();
}

void ButtonPanel::key_cb(lv_event_t *event) { press_key(panel_of(event)->controls_, lv_event_get_key(event)); }

}   // namespace display_test
