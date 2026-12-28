#if defined(LVGL_HOST_TEST)
/**
 * @file  follow_finger_test.cpp
 * @brief The page of the watch under a back swipe: when it moves, where it ends, and what it gives back.
 */
#include "swiped_page.h"
#include "tools/host_test.h"

#include "ui_kit/page_slide.h"

namespace {

/* The page with a finger on it that has gone so far. */
struct Swiping : SwipedPage {
    explicit Swiping(int32_t dx, int32_t dy = 0)
    {
        screen.press(screen.finger, 100, height() / 2);
        move(dx, dy);
    }
    void move(int32_t dx, int32_t dy = 0)
    {
        screen.slide(screen.finger, dx, dy, 100);
        screen.run(40);         /* the finger is read, and then looked at */
    }
    void let_go(uint32_t ms = 300)
    {
        screen.finger.down = false;
        screen.run(ms);
    }
};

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
