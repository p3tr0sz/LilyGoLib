#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  press_end_test.cpp
 * @brief Host tests for press_end(): every event that ends a press, and those that do not.
 */
#include "tools/host_test.h"

#include "ui_kit/press_end.h"

TEST(press_ends_when_the_finger_is_lifted)
{
    EXPECT_TRUE(press_end(LV_EVENT_RELEASED) == PressEnd::Lifted);
}

TEST(press_ends_when_the_control_loses_it)
{
    EXPECT_TRUE(press_end(LV_EVENT_PRESS_LOST) == PressEnd::Taken);
}

/* The back swipe: no RELEASED and no PRESS_LOST follow. */
TEST(press_ends_when_the_touch_is_reset)
{
    EXPECT_TRUE(press_end(LV_EVENT_INDEV_RESET) == PressEnd::Taken);
}

TEST(press_goes_on_through_every_other_event)
{
    const lv_event_code_t others[] = {
        LV_EVENT_PRESSED, LV_EVENT_PRESSING, LV_EVENT_SHORT_CLICKED, LV_EVENT_LONG_PRESSED,
        LV_EVENT_LONG_PRESSED_REPEAT, LV_EVENT_CLICKED, LV_EVENT_SCROLL_BEGIN, LV_EVENT_SCROLL,
        LV_EVENT_STATE_CHANGED, LV_EVENT_DELETE,
    };
    for (lv_event_code_t code : others) EXPECT_TRUE(press_end(code) == PressEnd::None);
}

/* Push-to-talk: what the watch does after each event while the person was talking. */
TEST(held_control_is_let_go_by_every_end_of_the_press)
{
    EXPECT_FALSE(held_after(LV_EVENT_RELEASED, true));
    EXPECT_FALSE(held_after(LV_EVENT_PRESS_LOST, true));    /* the page scrolls instead */
    EXPECT_FALSE(held_after(LV_EVENT_INDEV_RESET, true));   /* a back swipe that was too short */
    EXPECT_FALSE(held_after(LV_EVENT_CLICKED, true));
}

TEST(held_control_stays_held_until_the_press_ends)
{
    EXPECT_TRUE(held_after(LV_EVENT_PRESSED, false));
    EXPECT_TRUE(held_after(LV_EVENT_PRESSED, true));
    EXPECT_TRUE(held_after(LV_EVENT_PRESSING, true));
    EXPECT_TRUE(held_after(LV_EVENT_LONG_PRESSED, true));
    EXPECT_TRUE(held_after(LV_EVENT_STATE_CHANGED, true));
}

/* After a touch reset the finger may still be down and move over the control. */
TEST(held_control_is_not_held_again_without_a_new_press)
{
    EXPECT_FALSE(held_after(LV_EVENT_PRESSING, false));
    EXPECT_FALSE(held_after(LV_EVENT_LONG_PRESSED_REPEAT, false));
    EXPECT_FALSE(held_after(LV_EVENT_RELEASED, false));
}

#endif /* LIFECYCLE_HOST_TEST */
