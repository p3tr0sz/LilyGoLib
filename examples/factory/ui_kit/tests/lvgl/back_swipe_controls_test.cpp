#if defined(LVGL_HOST_TEST)
/**
 * @file  back_swipe_controls_test.cpp
 * @brief On the watch a swipe begins anywhere, but not on what is itself dragged sideways.
 */
#include "swiped_page.h"
#include "tools/host_test.h"
#include "ui_kit/back_swipe.h"

/* How often a swipe over a control goes back. It fills the page. */
template <typename Make> static int goes_back_over(Make make, bool lets_through = false)
{
    SwipedPage page;
    lv_obj_t *const control = make(page.root);
    lv_obj_set_size(control, LV_PCT(100), LV_PCT(100));
    if (lets_through) lv_obj_add_flag(control, UI_FLAG_SWIPE_BACK_OK);
    page.screen.run(50);
    page.swipe(150, 150);
    return page.times_back;
}

static lv_obj_t *make_slider(lv_obj_t *parent) { return lv_slider_create(parent); }
static lv_obj_t *make_field(lv_obj_t *parent) { return lv_textarea_create(parent); }
static lv_obj_t *make_keys(lv_obj_t *parent) { return lv_keyboard_create(parent); }
static lv_obj_t *make_arc(lv_obj_t *parent) { return lv_arc_create(parent); }
/* It only shows something, and a finger finds the button in it. */
static lv_obj_t *make_gauge(lv_obj_t *parent)
{
    lv_obj_t *const arc = lv_arc_create(parent);
    lv_obj_remove_flag(arc, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_size(lv_button_create(arc), LV_PCT(100), LV_PCT(100));
    return arc;
}

/* A box with something wider or higher in it. */
static lv_obj_t *box_with(lv_obj_t *parent, int32_t width, int32_t height)
{
    lv_obj_t *const box = lv_obj_create(parent);
    lv_obj_set_size(lv_obj_create(box), width, height);
    return box;
}
static lv_obj_t *make_wide_box(lv_obj_t *parent) { return box_with(parent, 1000, 100); }
static lv_obj_t *make_list(lv_obj_t *parent) { return box_with(parent, 100, 1000); }
static lv_obj_t *make_wide_list(lv_obj_t *parent)
{
    lv_obj_t *const list = box_with(parent, 1000, 1000);
    lv_obj_set_scroll_dir(list, LV_DIR_VER);
    return list;
}

TEST(swipe_leaves_a_drag_to_a_control_that_uses_it)
{
    EXPECT_EQ(goes_back_over(make_slider), 0);
    EXPECT_EQ(goes_back_over(make_field), 0);
    EXPECT_EQ(goes_back_over(make_keys), 0);
    EXPECT_EQ(goes_back_over(make_arc), 0);
    EXPECT_EQ(goes_back_over(make_wide_box), 0);
}

TEST(swipe_goes_back_over_what_does_not_move_sideways)
{
    EXPECT_EQ(goes_back_over(make_gauge), 1);
    EXPECT_EQ(goes_back_over(make_list), 1);
    EXPECT_EQ(goes_back_over(make_wide_list), 1);
}

TEST(swipe_goes_back_over_a_control_that_lets_it_through)
{
    EXPECT_EQ(goes_back_over(make_keys, true), 1);
    EXPECT_EQ(goes_back_over(make_wide_box, true), 1);
}

/* There it begins at the edge, where nobody drags a control. */
TEST(swipe_on_a_small_screen_goes_back_over_every_control)
{
    const OnBoard s3(Board::S3);
    SwipedPage page;
    lv_obj_t *const slider = lv_slider_create(page.root);
    lv_obj_set_size(slider, LV_PCT(100), LV_PCT(100));
    page.screen.run(50);
    page.swipe(5, 100);
    EXPECT_EQ(page.times_back, 1);
}
#endif /* LVGL_HOST_TEST */
