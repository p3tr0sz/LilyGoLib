#include "swipe_path.h"

#include "back_swipe.h"
#include "screen_size.h"

static constexpr int32_t EDGE_PX = 20;
static constexpr int32_t SHORTEST_PX = 40, LONGEST_PX = 80;

static int32_t width_of(lv_indev_t *finger) { return lv_display_get_horizontal_resolution(lv_indev_get_display(finger)); }

static bool is_dragged_sideways(lv_obj_t *object)
{
    if (lv_obj_check_type(object, &lv_slider_class) || lv_obj_check_type(object, &lv_textarea_class)
        || lv_obj_has_class(object, &lv_buttonmatrix_class)) return true;
    if (lv_obj_check_type(object, &lv_arc_class) && lv_obj_has_flag(object, LV_OBJ_FLAG_CLICKABLE)) return true;
    return lv_obj_has_flag(object, LV_OBJ_FLAG_SCROLLABLE) && (lv_obj_get_scroll_dir(object) & LV_DIR_HOR)
           && (lv_obj_get_scroll_left(object) > 0 || lv_obj_get_scroll_right(object) > 0);
}

static bool is_for_a_control(lv_obj_t *root, lv_obj_t *touched)
{
    for (lv_obj_t *object = touched; object && object != root; object = lv_obj_get_parent(object)) {
        if (lv_obj_has_flag(object, UI_FLAG_SWIPE_BACK_OK)) return false;
        if (is_dragged_sideways(object)) return true;
    }
    return false;
}

SwipePath::SwipePath(lv_indev_t *finger, lv_point_t start, SwipeFrom from)
    : from_(from), start_(start), began_at_(lv_tick_get()), far_enough_(LV_CLAMP(SHORTEST_PX, width_of(finger) / 5, LONGEST_PX)) {}

std::optional<SwipePath> SwipePath::begin(lv_indev_t *finger, lv_obj_t *root, lv_obj_t *touched)
{
    lv_point_t point;
    lv_indev_get_point(finger, &point);
    const int32_t width = width_of(finger);
    if (point.x < 0 || point.x >= width) return std::nullopt;
    if (!ui_is_small_screen()) {
        if (is_for_a_control(root, touched)) return std::nullopt;
        return SwipePath(finger, point, SwipeFrom::LeftEdge);
    }
    if (point.x < EDGE_PX) return SwipePath(finger, point, SwipeFrom::LeftEdge);
    if (point.x >= width - EDGE_PX) return SwipePath(finger, point, SwipeFrom::RightEdge);
    return std::nullopt;
}

SwipeProgress SwipePath::progress_at(lv_point_t point) const
{
    SwipeProgress progress;
    const int32_t along = (point.x - start_.x) * static_cast<int32_t>(from_);
    progress.inward = LV_MAX(along, 0);
    progress.outward = LV_MAX(-along, 0);
    progress.vertical = LV_ABS(point.y - start_.y);
    progress.of_256 = LV_CLAMP(0, progress.inward * 256 / far_enough_, 256);
    progress.goes_back = progress.of_256 == 256 && progress.inward >= progress.vertical * 2;
    return progress;
}
