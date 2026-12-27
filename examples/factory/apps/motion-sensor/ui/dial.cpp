#include "dial.h"

#include "apps/motion-sensor/domain/ball_place.h"
#include "ui_kit/made.h"
#include "ui_kit/theme.h"

namespace motion_sensor {

static constexpr int32_t RING_SIZE = 150;
static constexpr int32_t BALL_SIZE = 34;
static constexpr int32_t FREE_RADIUS = (RING_SIZE - BALL_SIZE) / 2 - 2;

void Dial::build(lv_obj_t *parent)
{
    ring_ = ui_made(lv_arc_create(parent));
    lv_arc_set_bg_angles(ring_, 0, 360);
    lv_arc_set_value(ring_, 360);
    lv_obj_remove_style(ring_, nullptr, LV_PART_KNOB);
    lv_obj_remove_flag(ring_, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_size(ring_, RING_SIZE, RING_SIZE);

    ball_ = ui_made(lv_obj_create(ring_));
    lv_obj_set_size(ball_, BALL_SIZE, BALL_SIZE);
    lv_obj_set_style_radius(ball_, LV_RADIUS_CIRCLE, 0);
    lv_obj_add_style(ball_, ui_accent_button_style(), 0);
    lv_obj_set_style_shadow_width(ball_, 12, 0);
    lv_obj_set_style_shadow_opa(ball_, LV_OPA_40, 0);
    lv_obj_center(ball_);
    take_colors_of_theme();
}

void Dial::show(float roll, float pitch)
{
    const BallPlace place = ball_place(roll, pitch, FREE_RADIUS);
    lv_obj_align(ball_, LV_ALIGN_CENTER, place.x, place.y);
}

/* The ball itself follows by its style. */
void Dial::take_colors_of_theme()
{
    lv_obj_set_style_shadow_color(ball_, UI_COLOR_ACCENT, 0);
}

}   // namespace motion_sensor
