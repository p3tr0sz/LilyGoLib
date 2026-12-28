#include "swipe_bubble.h"

#include "fonts.h"
#include "theme.h"

static constexpr int32_t SMALLEST_PX = 64, LARGEST_PX = 88;
static constexpr int32_t FROM_TOP_AND_BOTTOM_PX = 8;
static constexpr int32_t ARROW_DOWN_PX = 2;
static constexpr int32_t SHOWS_AFTER_PX = 10;
static constexpr int32_t SHOWN_PART = 3;                /* at most a third of it comes in */
static constexpr int32_t STEP_WHEN_ACCEPTED_PX = 8;
static constexpr uint32_t LEAVES_IN_MS = 140;

SwipeBubble::~SwipeBubble()
{
    if (bubble_) lv_obj_delete(bubble_);
}

void SwipeBubble::prepare(lv_display_t *display, SwipeFrom from)
{
    from_ = from;
    if (bubble_) lv_obj_delete(bubble_);
    bubble_ = lv_obj_create(lv_display_get_layer_top(display));
    if (!bubble_) return;
    lv_obj_set_size(bubble_, SMALLEST_PX, SMALLEST_PX);
    lv_obj_set_style_bg_color(bubble_, UI_COLOR_ACCENT_DIM, 0);
    lv_obj_set_style_bg_opa(bubble_, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(bubble_, 0, 0);
    lv_obj_set_style_radius(bubble_, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_pad_all(bubble_, 0, 0);
    lv_obj_remove_flag(bubble_, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_remove_flag(bubble_, LV_OBJ_FLAG_CLICKABLE);

    arrow_ = lv_label_create(bubble_);
    if (!arrow_) {
        lv_obj_delete(bubble_);
        bubble_ = nullptr;
        return;
    }
    lv_label_set_text(arrow_, from == SwipeFrom::LeftEdge ? LV_SYMBOL_LEFT : LV_SYMBOL_RIGHT);
    lv_obj_set_style_text_color(arrow_, lv_color_white(), 0);
    lv_obj_set_style_text_font(arrow_, ui_swipe_arrow_font(), 0);
    lv_obj_center(arrow_);
}

/* The arrow is in the middle of the part that shows. */
void SwipeBubble::place(lv_display_t *display, int32_t finger_y, int32_t progress)
{
    const int32_t width = lv_display_get_horizontal_resolution(display), height = lv_display_get_vertical_resolution(display);
    const int32_t diameter = SMALLEST_PX + progress * (LARGEST_PX - SMALLEST_PX) / 256;
    const int32_t shown = diameter * progress / SHOWN_PART / 256, hidden_half = (diameter - shown) / 2;
    const bool is_left = from_ == SwipeFrom::LeftEdge;
    lv_obj_set_size(bubble_, diameter, diameter);
    lv_obj_set_pos(bubble_, is_left ? shown - diameter : width - shown,
                   LV_CLAMP(FROM_TOP_AND_BOTTOM_PX, finger_y - diameter / 2, height - diameter - FROM_TOP_AND_BOTTOM_PX));
    lv_obj_update_layout(arrow_);
    lv_obj_align(arrow_, LV_ALIGN_CENTER, is_left ? hidden_half : -hidden_half, ARROW_DOWN_PX);
}

void SwipeBubble::show(lv_display_t *display, int32_t finger_y, const SwipeProgress &progress)
{
    if (!bubble_) return;
    if (progress.inward < SHOWS_AFTER_PX) {
        lv_obj_add_flag(bubble_, LV_OBJ_FLAG_HIDDEN);
        return;
    }
    lv_obj_remove_flag(bubble_, LV_OBJ_FLAG_HIDDEN);
    lv_obj_move_to_index(bubble_, -1);
    lv_obj_set_style_opa(bubble_, progress.of_256 * LV_OPA_90 / 256, 0);
    lv_obj_set_style_bg_color(bubble_, progress.goes_back ? UI_COLOR_ACCENT : UI_COLOR_ACCENT_DIM, 0);
    place(display, finger_y, progress.of_256);
}

void SwipeBubble::leave_to(int32_t x)
{
    lv_obj_t *const bubble = bubble_;
    bubble_ = arrow_ = nullptr;
    lv_anim_t slide;
    lv_anim_init(&slide);
    lv_anim_set_var(&slide, bubble);
    lv_anim_set_values(&slide, lv_obj_get_x(bubble), x);
    lv_anim_set_duration(&slide, LEAVES_IN_MS);
    lv_anim_set_path_cb(&slide, lv_anim_path_ease_out);
    lv_anim_set_exec_cb(&slide, [](void *moved, int32_t to) { lv_obj_set_x(static_cast<lv_obj_t *>(moved), to); });
    lv_anim_start(&slide);
    lv_obj_fade_out(bubble, LEAVES_IN_MS, 0);
    lv_obj_delete_delayed(bubble, LEAVES_IN_MS + 20);
}

void SwipeBubble::leave_accepted()
{
    if (bubble_) leave_to(lv_obj_get_x(bubble_) + static_cast<int32_t>(from_) * STEP_WHEN_ACCEPTED_PX);
}

void SwipeBubble::leave_cancelled()
{
    if (!bubble_) return;
    leave_to(from_ == SwipeFrom::LeftEdge ? -lv_obj_get_width(bubble_) : lv_display_get_horizontal_resolution(nullptr));
}
