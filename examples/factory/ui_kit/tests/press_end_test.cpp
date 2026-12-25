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

#endif /* LIFECYCLE_HOST_TEST */
