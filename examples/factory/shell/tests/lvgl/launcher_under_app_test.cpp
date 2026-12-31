#if defined(LVGL_HOST_TEST)
/**
 * @file  launcher_under_app_test.cpp
 * @brief While a finger moves the page of an app aside, the launcher shows under it, and it is there at once when the app
 *        has closed.
 */
#include "staged_watch.h"

#include "ui_kit/page_move.h"
#include "ui_kit/tests/lvgl/board_of_test.h"

#include <algorithm>

namespace {

struct SwipedApp : StagedWatch {
    SwipedApp()
    {
        host.open(app);
        screen.run(300);
        start_anew();
    }
    lv_obj_t *page() const { return lv_obj_get_child(app_tile, 0); }
    void finger_goes(int32_t dx)
    {
        screen.press(screen.finger, 100, lv_display_get_vertical_resolution(nullptr) / 2);
        screen.slide(screen.finger, dx, 0, 100);
        screen.run(40);
    }
    void finger_lets_go()
    {
        screen.finger.down = false;
        screen.run(400);
    }
    bool is_launcher_under_app()
    {
        lv_obj_update_layout(tiles);
        return lv_obj_get_y(launcher_tile) == lv_obj_get_y(app_tile);
    }
    static bool was_asked(const char *what) { return std::find(s_asked.begin(), s_asked.end(), what) != s_asked.end(); }
};

}   // namespace

TEST(launcher_shows_under_the_page_that_a_finger_moves_and_comes_without_a_wipe)
{
    SwipedApp watch;
    EXPECT_FALSE(watch.is_launcher_under_app());
    watch.finger_goes(150);
    EXPECT_TRUE(watch.is_launcher_under_app());
    EXPECT_TRUE(watch.is_app_in_front());
    EXPECT_EQ(s_asked.front(), "launcher shows");
    watch.finger_lets_go();
    EXPECT_FALSE(watch.is_app_in_front());
    EXPECT_FALSE(watch.is_launcher_under_app());
    EXPECT_TRUE(SwipedApp::was_asked("launcher returns"));
    EXPECT_FALSE(SwipedApp::was_asked("wipe from the left"));
    EXPECT_EQ(lv_obj_get_scroll_y(watch.tiles), 0);
}

TEST(launcher_goes_from_under_the_page_that_slides_back_and_the_next_close_wipes)
{
    SwipedApp watch;
    watch.finger_goes(50);
    EXPECT_TRUE(watch.is_launcher_under_app());
    watch.finger_lets_go();
    EXPECT_TRUE(watch.is_app_in_front());
    EXPECT_FALSE(watch.is_launcher_under_app());
    watch.host.close_old_app();
    EXPECT_TRUE(SwipedApp::was_asked("wipe from the left"));
}

TEST(launcher_does_not_show_under_an_app_that_takes_the_way_back_for_itself)
{
    SwipedApp watch;
    ui_back_stays_in_app_when(lv_obj_get_child(watch.page(), 2), [] { return true; });
    watch.finger_goes(50);
    EXPECT_FALSE(watch.is_launcher_under_app());
    EXPECT_FALSE(SwipedApp::was_asked("launcher shows"));
    watch.finger_lets_go();
}

TEST(launcher_is_whole_when_the_app_closes_by_itself_under_the_finger)
{
    SwipedApp watch;
    watch.finger_goes(80);
    watch.host.close_old_app();
    EXPECT_FALSE(watch.is_launcher_under_app());
    EXPECT_FALSE(watch.is_app_in_front());
    EXPECT_EQ(lv_obj_get_scroll_y(watch.tiles), 0);
    watch.finger_lets_go();
    EXPECT_TRUE(watch.host.open(watch.app));
    EXPECT_TRUE(watch.is_app_in_front());
}
#endif /* LVGL_HOST_TEST */
