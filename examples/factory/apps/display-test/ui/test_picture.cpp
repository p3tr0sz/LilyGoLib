#include "test_picture.h"

#include "apps/display-test/domain/display_pattern.h"
#include "ui_kit/made.h"

namespace display_test {

void TestPicture::build(lv_obj_t *root)
{
    widget_ = ui_made(lv_obj_create(root));
    lv_obj_remove_style_all(widget_);
    lv_obj_set_size(widget_, LV_PCT(100), LV_PCT(100));
    lv_obj_set_style_bg_opa(widget_, LV_OPA_COVER, 0);
    lv_obj_remove_flag(widget_, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_event_cb(widget_, draw_cb, LV_EVENT_DRAW_MAIN, this);
    for (const lv_event_code_t code : { LV_EVENT_FOCUSED, LV_EVENT_SHORT_CLICKED, LV_EVENT_LONG_PRESSED, LV_EVENT_KEY }) {
        lv_obj_add_event_cb(widget_, input_cb, code, this);
    }
    step(0);
}

void TestPicture::step(int steps)
{
    pattern_ = pattern_after(pattern_, steps);
    lv_obj_set_style_bg_color(widget_, lv_color_hex(pattern_at(pattern_).background), 0);
    lv_obj_invalidate(widget_);             /* two patterns may have the same background */
}

void TestPicture::write_name(lv_obj_t *label) const
{
    lv_label_set_text_fmt(label, "%02d/%02d  %s", pattern_ + 1, PATTERN_COUNT, pattern_at(pattern_).name);
}

void TestPicture::take_keys(lv_group_t *group)
{
    if (!group) return;
    lv_group_add_obj(group, widget_);
    lv_group_focus_obj(widget_);
    lv_group_set_editing(group, true);
}

void TestPicture::give_up_keys() { lv_group_remove_obj(widget_); }

void TestPicture::draw_cb(lv_event_t *event)
{
    static_cast<const TestPicture *>(lv_event_get_user_data(event))->draw(lv_event_get_layer(event));
}

void TestPicture::draw(lv_layer_t *layer) const
{
    const DisplayPattern &pattern = pattern_at(pattern_);
    lv_area_t place;
    lv_obj_get_coords(widget_, &place);
    const PictureSize size = { lv_area_get_width(&place), lv_area_get_height(&place) };
    lv_draw_rect_dsc_t look;
    lv_draw_rect_dsc_init(&look);
    look.bg_opa = LV_OPA_COVER;
    for (int i = 0, count = pattern.rectangle_count(size); i < count; i++) {
        const ColoredRectangle part = pattern.rectangle(size, i);
        const int32_t left = place.x1 + part.x, top = place.y1 + part.y;
        const lv_area_t area = { left, top, left + part.width - 1, top + part.height - 1 };
        look.bg_color = lv_color_hex(part.color);
        lv_draw_rect(layer, &look, &area);
    }
}

void TestPicture::pressed(uint32_t key)
{
    if (key == LV_KEY_RIGHT || key == LV_KEY_DOWN || key == ' ') controls_.step(1);
    else if (key == LV_KEY_LEFT || key == LV_KEY_UP) controls_.step(-1);
    else press_key(controls_, key);
}

void TestPicture::input_cb(lv_event_t *event)
{
    TestPicture &self = *static_cast<TestPicture *>(lv_event_get_user_data(event));
    switch (lv_event_get_code(event)) {
        case LV_EVENT_FOCUSED:              /* a touch and the keyboard end the editing, without which an encoder steps to nothing */
            if (lv_group_t *const group = static_cast<lv_group_t *>(lv_obj_get_group(self.widget_))) lv_group_set_editing(group, true);
            break;
        case LV_EVENT_SHORT_CLICKED: self.controls_.tapped(); break;
        case LV_EVENT_LONG_PRESSED:
            if (is_held_by_key()) self.controls_.leave();
            else self.controls_.held();
            break;
        case LV_EVENT_KEY: self.pressed(lv_event_get_key(event)); break;
        default: break;
    }
}

}   // namespace display_test
