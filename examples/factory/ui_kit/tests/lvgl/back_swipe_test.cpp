#if defined(LVGL_HOST_TEST)
/**
 * @file  back_swipe_test.cpp
 * @brief When a finger goes back: how far, how straight, how fast, from where, over what. On the watch and on a small screen.
 */
#include "app_page.h"
#include "swiped_page.h"
#include "tools/host_test.h"
#include "ui_kit/back_swipe.h"
#include "ui_kit/key_holder.h"
#include "ui_kit/message_view.h"

/* The Ultra is 410 px wide: a fifth, but not above 80, is far enough. */
static constexpr int32_t FAR_ENOUGH = 80;
static constexpr int32_t FAR_ENOUGH_ON_S3 = 48;

TEST(swipe_goes_back_once_it_is_far_enough_and_is_felt_once)
{
    SwipedPage page;
    page.swipe(200, FAR_ENOUGH - 1);
    EXPECT_EQ(page.times_back, 0);
    EXPECT_EQ(page.felt(), 0);
    page.swipe(200, FAR_ENOUGH);
    EXPECT_EQ(page.times_back, 1);
    EXPECT_EQ(page.felt(), 1);
    EXPECT_EQ(page.taps, 0);
}

TEST(swipe_goes_back_by_where_the_finger_is_lifted)
{
    SwipedPage page;
    page.screen.press(page.screen.finger, 100, 250);
    page.screen.slide(page.screen.finger, 200, 0, 200);
    page.screen.slide(page.screen.finger, -180, 0, 200);
    page.screen.lift(page.screen.finger);
    page.screen.run(300);
    EXPECT_EQ(page.times_back, 0);
    EXPECT_EQ(page.felt(), 1);
}

TEST(swipe_on_the_watch_has_all_the_time_once_the_page_follows)
{
    SwipedPage page;
    page.swipe(100, 150, 0, 2500);
    EXPECT_EQ(page.times_back, 1);
}

TEST(swipe_does_not_go_back_when_it_is_steep_or_to_the_left)
{
    SwipedPage page;
    page.swipe(200, 100, 51);
    page.swipe(300, -150);
    EXPECT_EQ(page.times_back, 0);
    page.swipe(200, 100, 49);
    EXPECT_EQ(page.times_back, 1);
}

TEST(swipe_to_the_left_clicks_nothing_it_began_on)
{
    SwipedPage page;
    for (const uint32_t ms : { 100, 600, 1500 }) page.swipe(280, -150, 0, ms);
    page.swipe(280, -10);
    EXPECT_EQ(page.taps, 0);
    EXPECT_EQ(page.times_back, 0);
    EXPECT_EQ(page.x(), 0);
    EXPECT_EQ(page.felt(), 0);
}

TEST(swipe_to_the_left_that_is_hardly_one_is_still_a_tap)
{
    SwipedPage page;
    page.swipe(280, -9);
    EXPECT_EQ(page.taps, 1);
    page.swipe(280, -12, 8);            /* a finger that rolls */
    EXPECT_EQ(page.taps, 2);
}

TEST(tap_and_long_press_work_after_a_swipe_to_the_left)
{
    SwipedPage page;
    int long_presses = 0;
    count(page.button, LV_EVENT_LONG_PRESSED, long_presses);
    page.swipe(280, -150, 0, 900);
    EXPECT_EQ(long_presses, 0);
    page.swipe(280, 0, 0, 100);
    EXPECT_EQ(page.taps, 1);
    page.swipe(280, 0, 0, 600);
    EXPECT_EQ(long_presses, 1);
}

TEST(swipe_to_the_left_that_turns_round_takes_the_page_along)
{
    SwipedPage page;
    page.screen.press(page.screen.finger, 200, 250);
    page.screen.slide(page.screen.finger, -60, 0, 100);
    page.screen.slide(page.screen.finger, 200, 0, 200);
    page.screen.lift(page.screen.finger);
    page.screen.run(300);
    EXPECT_EQ(page.times_back, 1);
    EXPECT_EQ(page.taps, 0);
}

/* Its release, which allows the long press again, goes nowhere. */
TEST(page_deleted_under_a_swipe_to_the_left_leaves_the_long_press_as_it_was)
{
    {
        SwipedPage page;
        page.screen.press(page.screen.finger, 280, 250);
        page.screen.slide(page.screen.finger, -100, 0, 100);
        lv_obj_delete(page.root);
        page.root = nullptr;
    }
    SwipedPage page;
    int long_presses = 0;
    count(page.button, LV_EVENT_LONG_PRESSED, long_presses);
    page.swipe(280, 0, 0, 600);
    EXPECT_EQ(long_presses, 1);
}

/* It has done nothing for a second: the finger rests, or scrolls. */
TEST(swipe_that_did_not_begin_within_a_second_is_none)
{
    SwipedPage page;
    lv_indev_set_long_press_time(page.screen.finger.device, 5000);
    page.screen.press(page.screen.finger, 200, 250);
    page.screen.run(1050);
    page.screen.slide(page.screen.finger, 150, 0, 100);
    page.screen.lift(page.screen.finger);
    page.screen.run(300);
    lv_indev_set_long_press_time(page.screen.finger.device, 400);
    EXPECT_EQ(page.times_back, 0);
}

TEST(swipe_on_a_small_screen_begins_at_either_edge_and_goes_inward)
{
    const OnBoard s3(Board::S3);
    SwipedPage page;
    page.swipe(19, FAR_ENOUGH_ON_S3);
    EXPECT_EQ(page.times_back, 1);
    EXPECT_TRUE(page.asked_by == page.screen.finger.device);
    page.swipe(SwipedPage::width() - 20, -FAR_ENOUGH_ON_S3);
    EXPECT_EQ(page.times_back, 2);
    page.swipe(20, 100);
    page.swipe(SwipedPage::width() - 21, -100);
    page.swipe(5, FAR_ENOUGH_ON_S3 - 1);
    EXPECT_EQ(page.times_back, 2);
    EXPECT_EQ(page.x(), 0);
}

TEST(swipe_on_a_small_screen_clicks_nothing_it_began_on)
{
    const OnBoard s3(Board::S3);
    SwipedPage page;
    lv_obj_set_size(page.button, LV_PCT(100), LV_PCT(100));
    page.screen.run(50);
    page.swipe(5, 100);
    EXPECT_EQ(page.times_back, 1);
    EXPECT_EQ(page.taps, 0);
    page.swipe(5, 0);
    EXPECT_EQ(page.taps, 1);
}

/* The page does not scroll here, so the finger makes a long press, and that ends it even earlier. */
TEST(swipe_on_a_small_screen_ends_with_a_long_press_or_after_a_second)
{
    const OnBoard s3(Board::S3);
    SwipedPage page;
    page.swipe(5, 100, 0, 350);
    EXPECT_EQ(page.times_back, 1);
    page.swipe(5, 100, 0, 450);
    EXPECT_EQ(page.times_back, 1);
    lv_indev_set_long_press_time(page.screen.finger.device, 5000);
    page.swipe(5, 100, 0, 900);
    EXPECT_EQ(page.times_back, 2);
    page.swipe(5, 100, 0, 1050);
    EXPECT_EQ(page.times_back, 2);
    lv_indev_set_long_press_time(page.screen.finger.device, 400);
}

TEST(swipe_goes_back_on_the_innermost_page_only)
{
    SwipedPage below;
    SwipedPage above(below.root);
    EXPECT_TRUE(ui_swipe_back_root(above.button) == above.root);
    EXPECT_TRUE(ui_swipe_back_root(below.button) == below.root);
    EXPECT_TRUE(ui_swipe_back_root(lv_screen_active()) == nullptr);
    above.swipe(200, 150);
    EXPECT_EQ(above.times_back, 1);
    EXPECT_EQ(below.times_back, 0);
    EXPECT_EQ(below.x(), 0);
}

TEST(swipe_does_nothing_while_going_back_is_not_possible)
{
    SwipedPage page;
    lv_obj_add_state(page.back, LV_STATE_DISABLED);
    page.swipe(200, 150);
    EXPECT_EQ(page.times_back, 0);
    lv_obj_remove_state(page.back, LV_STATE_DISABLED);
    lv_obj_add_flag(page.root, LV_OBJ_FLAG_HIDDEN);
    page.swipe(200, 150);
    EXPECT_EQ(page.times_back, 0);
    lv_obj_remove_flag(page.root, LV_OBJ_FLAG_HIDDEN);
    page.swipe(200, 150);
    EXPECT_EQ(page.times_back, 1);
}

TEST(swipe_over_a_message_clicks_its_last_button_on_the_watch_only)
{
    for (const Board board : { Board::Ultra, Board::S3 }) {
        const OnBoard size(board);
        AppPage app;
        const char *const words[] = { "Delete", "Cancel" };
        lv_obj_t *const box = ui_show_message("Question", "Delete it?", words, 2);
        KeyHolder::end_held_press();
        int deleted = 0, cancelled = 0;
        count(ui_message_button(box, 0), LV_EVENT_CLICKED, deleted);
        count(ui_message_button(box, 1), LV_EVENT_CLICKED, cancelled);
        app.screen.run(50);
        lv_area_t place;
        lv_obj_get_coords(box, &place);
        app.screen.press(app.screen.finger, place.x1 + 10, place.y1 + 10);
        app.screen.slide(app.screen.finger, 120, 0, 100);
        app.screen.lift(app.screen.finger);
        app.screen.run(300);
        EXPECT_EQ(cancelled, board == Board::Ultra ? 1 : 0);
        EXPECT_EQ(deleted, 0);
        lv_msgbox_close(box);
        app.screen.run(500);
    }
}

TEST(swipe_sends_the_event_it_was_given)
{
    ScriptedScreen &screen = ScriptedScreen::get();
    lv_obj_t *const root = SwipedPage::full_size(lv_screen_active());
    int cancelled = 0;
    count(root, LV_EVENT_CANCEL, cancelled);
    ui_enable_edge_swipe_back(root, root, LV_EVENT_CANCEL);
    screen.press(screen.finger, 200, 250);
    screen.slide(screen.finger, 150, 0, 100);
    screen.lift(screen.finger);
    screen.run(300);
    EXPECT_EQ(cancelled, 1);
    lv_obj_delete(root);
}

TEST(board_without_touch_has_no_swipe_and_shows_its_back_button)
{
    {
        SwipedPage page;
        EXPECT_FALSE(lv_obj_is_visible(page.back));
    }
    const OnBoard pager(Board::Pager);
    SwipedPage page;
    page.swipe(5, 150);
    EXPECT_EQ(page.times_back, 0);
    EXPECT_TRUE(ui_swipe_back_root(page.button) == nullptr);
    EXPECT_TRUE(lv_obj_is_visible(page.back));
}
#endif /* LVGL_HOST_TEST */
