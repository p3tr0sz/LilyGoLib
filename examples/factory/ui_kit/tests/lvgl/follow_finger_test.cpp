#if defined(LVGL_HOST_TEST)
/**
 * @file  follow_finger_test.cpp
 * @brief The page of the watch under a back swipe: when it moves, where it ends, and what it gives back.
 */
#include "swiped_page.h"
#include "tools/host_test.h"

namespace {

void slide_by_its_owner(lv_obj_t *page, int32_t from, int32_t to)
{
    lv_anim_t slide;
    lv_anim_init(&slide);
    lv_anim_set_var(&slide, page);
    lv_anim_set_values(&slide, from, to);
    lv_anim_set_duration(&slide, 1000);
    lv_anim_set_exec_cb(&slide, [](void *object, int32_t x) { lv_obj_set_x(static_cast<lv_obj_t *>(object), x); });
    lv_anim_start(&slide);
}

}   // namespace

TEST(page_follows_the_finger_once_it_is_clearly_sideways)
{
    {
        Swiping page(9);
        EXPECT_EQ(page.x(), 0);
        EXPECT_FALSE(ui_swipe_back_is_moving(page.button));
        page.move(31);
        EXPECT_EQ(page.x(), 40);
        EXPECT_TRUE(ui_swipe_back_is_moving(page.button));
        page.move(-30);
        EXPECT_EQ(page.x(), 10);
    }
    Swiping steep(40, 20);
    EXPECT_EQ(steep.x(), 0);
}

TEST(page_let_go_too_early_slides_back_into_place)
{
    Swiping page(60);
    page.let_go(80);
    EXPECT_FALSE(ui_swipe_back_is_moving(page.button));
    EXPECT_TRUE(page.x() > 0 && page.x() < 60);
    page.screen.run(200);
    EXPECT_EQ(page.x(), 0);
    EXPECT_EQ(page.times_back, 0);
    EXPECT_EQ(page.taps, 0);
}

TEST(page_goes_back_when_it_has_slid_out)
{
    Swiping page(150);
    page.goes_when_asked = true;
    page.let_go(80);
    EXPECT_EQ(page.times_back, 0);
    EXPECT_TRUE(page.x() > 150);
    page.screen.run(200);
    EXPECT_EQ(page.times_back, 1);
    EXPECT_TRUE(page.asked_by == nullptr);
    EXPECT_TRUE(page.root == nullptr);
}

/* As an app that shows something else at once when it closes. With another animation under way, LVGL went on from the freed
 * slide of the page. */
TEST(page_that_draws_the_screen_as_it_goes_back_does_it_outside_the_animations)
{
    Swiping page(150);
    page.goes_when_asked = true;
    slide_by_its_owner(page.button, 0, 30);
    static bool s_is_slide_over = false;
    lv_obj_add_event_cb(page.back, [](lv_event_t *event) {
        const int32_t before = lv_obj_get_style_x(static_cast<lv_obj_t *>(lv_event_get_user_data(event)), LV_PART_MAIN);
        lv_refr_now(nullptr);
        s_is_slide_over = before >= SwipedPage::width();
    }, static_cast<lv_event_code_t>(LV_EVENT_CLICKED | LV_EVENT_PREPROCESS), page.root);
    page.let_go(400);
    EXPECT_TRUE(s_is_slide_over);
    EXPECT_EQ(page.times_back, 1);
    EXPECT_TRUE(page.root == nullptr);
}

TEST(page_deleted_between_its_slide_out_and_the_news_of_it_gets_no_back)
{
    Swiping page(150);
    page.let_go(40);
    page.screen.stall(300);
    lv_anim_refr_now();                     /* the slide ends, and nothing else has its turn yet */
    EXPECT_EQ(page.x(), SwipedPage::width());
    EXPECT_EQ(page.times_back, 0);
    lv_obj_delete(page.root);
    page.root = nullptr;
    page.screen.run(100);
    EXPECT_EQ(page.times_back, 0);
}

/* As the chat of the LoRa Hub, which shows its list on the same page. */
TEST(page_that_stays_when_it_is_asked_to_go_comes_back)
{
    Swiping page(150);
    page.let_go();
    EXPECT_EQ(page.times_back, 1);
    EXPECT_EQ(page.x(), 0);
}

TEST(page_caught_as_it_slides_back_goes_on_from_there_and_rests_where_it_did)
{
    Swiping page(70);
    page.let_go(60);
    const int32_t caught_at = page.x();
    EXPECT_TRUE(caught_at > 0);
    page.screen.press(page.screen.finger, 100, 250);
    EXPECT_TRUE(page.x() > 0 && page.x() <= caught_at);
    const int32_t held_at = page.x();
    page.move(20);
    EXPECT_EQ(page.x(), held_at + 20);
    page.let_go();
    EXPECT_EQ(page.x(), 0);
}

/* The back is owed: a second finger does not stop it. */
TEST(page_that_slides_out_is_not_caught)
{
    Swiping page(150);
    page.let_go(60);
    EXPECT_TRUE(page.x() < 380);
    page.screen.press(page.screen.finger, 380, 250);
    page.screen.run(300);
    EXPECT_EQ(page.times_back, 1);
}

TEST(page_that_its_owner_moves_does_not_follow_but_the_swipe_counts)
{
    SwipedPage page;
    slide_by_its_owner(page.root, 0, 20);
    page.screen.press(page.screen.finger, 100, 250);
    page.screen.slide(page.screen.finger, 150, 0, 100);
    EXPECT_TRUE(page.x() <= 20);
    EXPECT_FALSE(ui_swipe_back_is_moving(page.button));
    page.screen.lift(page.screen.finger);
    EXPECT_EQ(page.times_back, 1);
}

/* While it follows no press becomes a long one, and what is around it does not scroll. */
TEST(page_that_followed_gives_the_long_press_and_the_scrolling_back)
{
    for (const bool is_deleted : { false, true }) {
        Swiping page(60);
        lv_obj_t *const around = lv_obj_get_parent(page.root);
        EXPECT_FALSE(lv_obj_has_flag(around, LV_OBJ_FLAG_SCROLLABLE));
        page.screen.run(1500);
        EXPECT_TRUE(ui_swipe_back_is_moving(page.button));
        if (is_deleted) {
            lv_obj_delete(page.root);
            page.root = nullptr;
        } else {
            page.let_go();
        }
        EXPECT_TRUE(lv_obj_has_flag(around, LV_OBJ_FLAG_SCROLLABLE));
        page.let_go();
        lv_obj_t *const held = lv_button_create(around);
        lv_obj_set_size(held, LV_PCT(100), LV_PCT(100));
        int long_presses = 0;
        count(held, LV_EVENT_LONG_PRESSED, long_presses);
        page.screen.press(page.screen.finger, 100, 250);
        page.screen.run(450);
        page.screen.lift(page.screen.finger);
        EXPECT_EQ(long_presses, 1);
        lv_obj_delete(held);
    }
}

/* LVGL sends no release then. */
TEST(page_slides_back_when_the_press_is_dropped_under_the_finger)
{
    Swiping page(60);
    lv_indev_wait_release(page.screen.finger.device);
    page.let_go();
    EXPECT_EQ(page.x(), 0);
    EXPECT_FALSE(ui_swipe_back_is_moving(page.button));
}
#endif /* LVGL_HOST_TEST */
