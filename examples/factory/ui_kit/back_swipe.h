/**
 * @file  back_swipe.h
 * @brief Going back with a finger. On the watch a swipe to the right, begun anywhere, takes the page along; on a small screen
 *        it begins at the left or right edge and an arrow comes in. Nothing on a board without touch.
 *        On the watch a swipe to the left does nothing, and clicks nothing either.
 */
#pragma once

#include <lvgl.h>

/* An accepted swipe over `root` sends `back_event` to `back_target`, which may be hidden. When that does not delete `root`,
 * a page that slid out comes back. Pages can lie on each other: only the innermost one under the finger goes back. */
void ui_enable_edge_swipe_back(lv_obj_t *root, lv_obj_t *back_target, lv_event_code_t back_event = LV_EVENT_CLICKED);

/* The innermost object around `object` that has a back swipe, or nullptr. */
lv_obj_t *ui_swipe_back_root(lv_obj_t *object);

/* On the watch a swipe that begins on a slider, a text field, a button matrix or anything else that is dragged sideways is
 * for that. An object with this flag, and its children, let it through; it must then act on release, not on press
 * (LV_BUTTONMATRIX_CTRL_CLICK_TRIG). */
#define UI_FLAG_SWIPE_BACK_OK   LV_OBJ_FLAG_USER_2
