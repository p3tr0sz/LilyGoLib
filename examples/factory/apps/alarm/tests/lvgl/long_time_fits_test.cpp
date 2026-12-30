#if defined(LVGL_HOST_TEST)
/**
 * @file  long_time_fits_test.cpp
 * @brief The widest message after a change, "Rings in 6 days 23 h" and that a snooze has ended, is inside the screen of
 *        every board.
 */
#include "apps/alarm/ui/change_toast.h"
#include "tools/host_test.h"
#include "ui_kit/tests/lvgl/board_of_test.h"
#include "ui_kit/tests/lvgl/label_text.h"

using namespace alarms;

static constexpr uint32_t TOAST_MS = 2000, ALMOST_A_WEEK_S = (7 * 24 * 60 - 1) * 60;

static lv_area_t area_of(lv_obj_t *widget)
{
    lv_obj_update_layout(widget);
    lv_area_t area;
    lv_obj_get_coords(widget, &area);
    return area;
}

static bool is_inside(const lv_area_t &inner, const lv_area_t &outer)
{
    return inner.x1 >= outer.x1 && inner.x2 <= outer.x2 && inner.y1 >= outer.y1 && inner.y2 <= outer.y2;
}

TEST(long_time_in_a_message_is_inside_the_screen_of_every_board)
{
    for (const Board board : ALL_BOARDS) {
        const OnBoard on(board);
        say({ true, ALMOST_A_WEEK_S, true });
        lv_obj_t *const toast = lv_obj_get_child(lv_layer_top(), -1);
        lv_obj_t *const words = lv_obj_get_child(toast, 0);
        EXPECT_EQ(whole_text(words), "Rings in 6 days 23 h\nSnooze cancelled");
        EXPECT_TRUE(is_inside(area_of(toast), area_of(lv_layer_top())));
        EXPECT_TRUE(is_inside(area_of(words), area_of(toast)));
        ScriptedScreen::get().run(TOAST_MS);
    }
}
#endif /* LVGL_HOST_TEST */
