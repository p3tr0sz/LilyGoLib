#if defined(LVGL_HOST_TEST)
/**
 * @file  while_held_test.cpp
 * @brief while_held() with LVGL's own events: what starts with the press stops with every end of it.
 */
#include "tools/host_test.h"

#include "ui_kit/tests/lvgl/scripted_screen.h"
#include "ui_kit/while_held.h"

static bool talking;
static int starts, ends;

static const WhileHeld TALK = {
    []() { talking = true; starts++; },
    []() { talking = false; ends++; },
};

/* A talk button in the middle of the screen, gone at the end of the test. */
class TalkButton {
public:
    TalkButton() : screen(ScriptedScreen::get())
    {
        talking = false;
        starts = ends = 0;
        button = lv_button_create(lv_screen_active());
        lv_obj_set_size(button, 200, 200);
        lv_obj_center(button);
        lv_group_add_obj(screen.group, button);
        while_held(button, TALK);
        screen.run(50);
    }

    ~TalkButton()
    {
        if (button) lv_obj_delete(button);
        EXPECT_EQ(starts, ends);
        screen.finger.down = screen.encoder.down = false;
        screen.run(100);
    }

    void press() { screen.press(screen.finger, 205, 251); }

    ScriptedScreen &screen;
    lv_obj_t *button;
};

TEST(talk_lasts_from_the_press_to_the_release)
{
    TalkButton talk;
    EXPECT_FALSE(talking);
    talk.press();
    EXPECT_TRUE(talking);
    talk.screen.run(5000);
    EXPECT_TRUE(talking);
    talk.screen.lift(talk.screen.finger);
    EXPECT_FALSE(talking);
    EXPECT_EQ(1, starts);
}

/* What a back swipe does when it ends. */
TEST(talk_stops_when_the_touch_is_reset_and_does_not_start_again)
{
    TalkButton talk;
    talk.press();
    lv_indev_reset(talk.screen.finger.device, nullptr);
    EXPECT_FALSE(talking);
    talk.screen.run(100);
    talk.screen.lift(talk.screen.finger);
    EXPECT_FALSE(talking);
}

TEST(talk_stops_when_the_button_loses_the_press)
{
    TalkButton talk;
    lv_obj_remove_flag(talk.button, LV_OBJ_FLAG_PRESS_LOCK);
    talk.press();
    talk.screen.slide(talk.screen.finger, 0, 120, 100);     /* the button ends after 100 px */
    EXPECT_FALSE(talking);
}

TEST(talk_stops_when_the_button_is_deleted)
{
    TalkButton talk;
    talk.press();
    lv_obj_delete(talk.button);
    talk.button = nullptr;
    EXPECT_FALSE(talking);
}

TEST(talk_does_not_end_when_a_button_nobody_holds_is_deleted)
{
    TalkButton talk;
    lv_obj_delete(talk.button);
    talk.button = nullptr;
    EXPECT_EQ(0, ends);
}

TEST(talk_stops_when_the_held_button_loses_the_focus)
{
    TalkButton talk;
    talk.screen.press(talk.screen.encoder);
    EXPECT_TRUE(talking);
    lv_group_remove_obj(talk.button);
    EXPECT_FALSE(talking);
}

TEST(talk_works_with_the_button_of_an_encoder)
{
    TalkButton talk;
    talk.screen.press(talk.screen.encoder);
    talk.screen.run(2000);
    EXPECT_TRUE(talking);
    talk.screen.lift(talk.screen.encoder);
    EXPECT_FALSE(talking);
}

TEST(talk_can_start_again)
{
    TalkButton talk;
    for (int i = 0; i < 3; i++) {
        talk.press();
        EXPECT_TRUE(talking);
        talk.screen.lift(talk.screen.finger);
        EXPECT_FALSE(talking);
    }
    EXPECT_EQ(3, starts);
}

#endif /* LVGL_HOST_TEST */
