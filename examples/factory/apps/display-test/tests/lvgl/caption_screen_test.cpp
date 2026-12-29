#if defined(LVGL_HOST_TEST)
/**
 * @file  caption_screen_test.cpp
 * @brief The screen of the watch: which picture comes next, how long its name shows, and every way out.
 */
#include "open_display_test.h"
#include "services/display/display.h"
#include "tools/host_test.h"

using namespace display_test;

static constexpr int32_t X = 200, Y = 200;
static constexpr int32_t ON_THE_CAPTION_Y = 440;

TEST(display_test_opens_with_the_first_picture_and_its_name)
{
    OpenCaption open;
    EXPECT_EQ(open.words(), "01/13  Black");
    EXPECT_TRUE(find_text(open.content, "Tap: next  " LV_SYMBOL_BULLET "  Hold: previous\nSwipe right: exit") != nullptr);
}

TEST(display_test_name_goes_after_two_seconds_and_comes_with_the_next_picture)
{
    OpenCaption open;
    open.run(1900);
    EXPECT_EQ(open.words(), "01/13  Black");
    open.run(150);
    EXPECT_EQ(open.words(), "");
    open.tap(X, Y);
    EXPECT_EQ(open.words(), "02/13  White");
    open.run(1500);
    open.tap(X, Y);
    open.run(1500);
    EXPECT_EQ(open.words(), "03/13  Red");      /* two seconds from the last one */
    open.run(600);
    EXPECT_EQ(open.words(), "");
}

TEST(display_test_tap_is_the_next_picture_and_a_hold_the_one_before)
{
    OpenCaption open;
    open.hold(X, Y);
    EXPECT_EQ(open.words(), "13/13  Checker");
    open.hold(X, Y);
    EXPECT_EQ(open.words(), "12/13  Grid");
    open.tap(X, Y);
    open.tap(X, Y);
    EXPECT_EQ(open.words(), "01/13  Black");
}

TEST(display_test_tap_on_the_name_is_one_on_the_picture)
{
    OpenCaption open;
    open.tap(X, ON_THE_CAPTION_Y);
    EXPECT_EQ(open.words(), "02/13  White");
}

/* So it was before the app was rewritten; whether it is wanted is not decided. */
TEST(display_test_swipe_up_or_down_is_the_next_picture)
{
    OpenCaption open;
    open.swipe(X, 100, 0, 250);
    EXPECT_EQ(open.words(), "02/13  White");
    open.swipe(X, 350, 0, -250);
    EXPECT_EQ(open.words(), "03/13  Red");
    EXPECT_EQ(open.times_back(), 0);
}

TEST(display_test_swipe_right_goes_back_and_changes_no_picture)
{
    OpenCaption open;
    open.swipe(60, Y, 300, 0);
    EXPECT_EQ(open.times_back(), 1);
    EXPECT_EQ(open.words(), "01/13  Black");
}

TEST(display_test_obeys_the_keys)
{
    OpenCaption open;
    for (const uint32_t key : { uint32_t(LV_KEY_RIGHT), uint32_t(LV_KEY_DOWN), uint32_t(' ') }) open.press_key(key);
    EXPECT_EQ(open.words(), "04/13  Green");
    for (const uint32_t key : { LV_KEY_LEFT, LV_KEY_UP }) open.press_key(key);
    EXPECT_EQ(open.words(), "02/13  White");
    open.press_key('h');
    EXPECT_EQ(open.words(), "");
    open.press_key('H');
    EXPECT_EQ(open.words(), "02/13  White");
    open.run(2100);
    EXPECT_EQ(open.words(), "");                /* also when a key showed it */
    open.press_key(LV_KEY_ENTER);
    EXPECT_EQ(open.words(), "03/13  Red");
    EXPECT_EQ(open.closer.times_asked, 0);
    open.press_key(LV_KEY_ESC);
    EXPECT_EQ(open.closer.times_asked, 1);
}

/* A touch ends the editing of the group, and then an encoder would move the focus. */
TEST(display_test_still_obeys_the_keys_after_a_touch)
{
    OpenCaption open;
    open.tap(X, Y);
    EXPECT_TRUE(lv_group_get_editing(open.screen.group));
    open.turn(1);
    EXPECT_EQ(open.words(), "03/13  Red");
    open.turn(-2);
    EXPECT_EQ(open.words(), "01/13  Black");
}

TEST(display_test_enter_held_leaves)
{
    OpenCaption open;
    open.press_key(LV_KEY_ENTER, 600);
    EXPECT_EQ(open.closer.times_asked, 1);
    EXPECT_EQ(open.words(), "01/13  Black");
}

TEST(display_test_obeys_the_button_of_the_board)
{
    OpenCaption open;
    EXPECT_TRUE(open.press_button(ButtonPress::Click));
    EXPECT_TRUE(open.press_button(ButtonPress::Click));
    EXPECT_EQ(open.words(), "03/13  Red");
    EXPECT_FALSE(open.press_button(ButtonPress::DoubleClick));
    for (const ButtonPress press : { ButtonPress::Click, ButtonPress::DoubleClick }) {
        EXPECT_FALSE(open.app.buttons->handle_button(AppButton::Power, press));
    }
    EXPECT_EQ(open.words(), "03/13  Red");
    EXPECT_EQ(open.closer.times_asked, 0);
    EXPECT_TRUE(open.press_button(ButtonPress::LongPress));
    EXPECT_EQ(open.closer.times_asked, 1);
}

TEST(display_test_name_waits_in_the_dark)
{
    OpenCaption open;
    open.app.power->screen_off();
    open.run(5000);
    EXPECT_EQ(open.words(), "01/13  Black");    /* to hide it would be to draw */
    open.app.power->screen_on();
    open.run(1900);
    EXPECT_EQ(open.words(), "01/13  Black");
    open.run(150);
    EXPECT_EQ(open.words(), "");
    open.app.power->screen_off();
    open.app.power->screen_on();
    EXPECT_EQ(open.words(), "");                /* the light does not bring it back */
}

/* A message holds the display lit too, and is gone first. */
TEST(display_test_keeps_the_display_lit_until_it_closes)
{
    EXPECT_TRUE(display_may_go_dark());
    {
        OpenCaption open;
        EXPECT_FALSE(display_may_go_dark());
        { const ScreenStaysOn message; }
        EXPECT_FALSE(display_may_go_dark());
        open.close();
        EXPECT_TRUE(display_may_go_dark());
    }
    OpenPanel<Board::S3> panel;
    EXPECT_FALSE(display_may_go_dark());
    panel.close();
    EXPECT_TRUE(display_may_go_dark());
}
#endif /* LVGL_HOST_TEST */
