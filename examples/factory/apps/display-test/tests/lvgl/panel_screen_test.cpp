#if defined(LVGL_HOST_TEST)
/**
 * @file  panel_screen_test.cpp
 * @brief The screen of the other boards: its four buttons by touch and by encoder, and the picture alone.
 */
#include "open_display_test.h"
#include "tools/host_test.h"

using namespace display_test;

/* The buttons, on the S3: 216 wide in the middle of 240, 84 high and 12 from the bottom. */
static constexpr int32_t PREVIOUS = 40, NEXT = 95, HIDE = 145, LEAVE = 200, BUTTONS_Y = 199;
static constexpr int32_t X = 120, Y = 60;

TEST(display_test_panel_lies_where_it_did)
{
    OpenPanel<Board::S3> small;
    lv_obj_t *const box = lv_obj_get_parent(find_text(small.content, "01/13  Black"));
    EXPECT_EQ(lv_obj_get_width(box), 216);
    EXPECT_EQ(lv_obj_get_y2(box), 240 - 12);
    small.close();
    OpenPanel<Board::Pager> wide;
    EXPECT_EQ(lv_obj_get_width(lv_obj_get_parent(find_text(wide.content, "01/13  Black"))), 456);
}

TEST(display_test_panel_buttons_by_touch)
{
    OpenPanel<Board::S3> open;
    lv_obj_t *const next = lv_group_get_focused(open.screen.group);
    EXPECT_EQ(open.words(), "01/13  Black");
    open.tap(PREVIOUS, BUTTONS_Y);
    EXPECT_EQ(open.words(), "13/13  Checker");
    EXPECT_TRUE(lv_group_get_focused(open.screen.group) == next);       /* the outline is for the keys, no finger moves it */
    open.tap(NEXT, BUTTONS_Y);
    open.tap(NEXT, BUTTONS_Y);
    EXPECT_EQ(open.words(), "02/13  White");
    open.hold(NEXT, BUTTONS_Y);
    EXPECT_EQ(open.words(), "02/13  White");
    open.tap(HIDE, BUTTONS_Y);
    EXPECT_EQ(open.words(), "");
    open.tap(X, Y);
    EXPECT_EQ(open.closer.times_asked, 0);
    open.tap(LEAVE, BUTTONS_Y);
    EXPECT_EQ(open.closer.times_asked, 1);
}

TEST(display_test_picture_by_touch_shows_its_panel_first)
{
    OpenPanel<Board::S3> open;
    open.tap(X, Y);
    EXPECT_EQ(open.words(), "02/13  White");
    open.hold(X, Y);
    EXPECT_EQ(open.words(), "");
    open.tap(X, Y);
    EXPECT_EQ(open.words(), "02/13  White");
    open.tap(X, Y);
    EXPECT_EQ(open.words(), "03/13  Red");
    open.hold(X, Y);
    open.hold(X, Y);
    EXPECT_EQ(open.words(), "03/13  Red");
}

/* With the page of the pager, whose widgets pass their events up. */
TEST(display_test_panel_buttons_by_encoder)
{
    OpenPanel<Board::Pager> open;
    open.press_encoder();
    EXPECT_EQ(open.words(), "02/13  White");
    open.turn(-1);
    open.press_encoder();
    open.press_encoder();
    EXPECT_EQ(open.words(), "13/13  Checker");
    open.turn(3);
    open.press_encoder();
    EXPECT_EQ(open.closer.times_asked, 1);
    EXPECT_EQ(open.times_back(), 0);
}

TEST(display_test_encoder_goes_round_the_buttons_and_the_way_back)
{
    OpenPanel<Board::Pager> open;
    lv_obj_t *const next = lv_group_get_focused(open.screen.group);
    open.turn(3);
    EXPECT_TRUE(lv_group_get_focused(open.screen.group) == last_back_button());
    open.turn(2);
    EXPECT_TRUE(lv_group_get_focused(open.screen.group) == next);
    EXPECT_EQ(open.words(), "01/13  Black");
    open.press_key('h');
    open.press_key('h');
    open.turn(5);                               /* and not over the picture, which had the keys meanwhile */
    EXPECT_TRUE(lv_group_get_focused(open.screen.group) == next);
    EXPECT_EQ(open.words(), "01/13  Black");
}

TEST(display_test_encoder_steps_while_the_panel_is_hidden)
{
    OpenPanel<Board::Pager> open;
    open.turn(1);
    open.press_encoder();                       /* Hide */
    EXPECT_EQ(open.words(), "");
    open.turn(2);
    open.press_encoder();
    EXPECT_EQ(open.words(), "03/13  Red");      /* the press only showed the panel */
    open.press_encoder();
    EXPECT_EQ(open.words(), "04/13  Green");    /* and "Next" has the focus again */
}

TEST(display_test_encoder_held_leaves_with_and_without_the_panel)
{
    OpenPanel<Board::Pager> open;
    open.press_encoder(600);
    EXPECT_EQ(open.closer.times_asked, 1);
    EXPECT_EQ(open.words(), "01/13  Black");
    open.press_key('h');
    open.press_encoder(600);
    EXPECT_EQ(open.closer.times_asked, 2);
    EXPECT_EQ(open.words(), "");
}

TEST(display_test_panel_obeys_the_keys)
{
    OpenPanel<Board::Pager> open;
    set_backspace_back(false);
    open.press_key(LV_KEY_DOWN);
    EXPECT_EQ(open.words(), "01/13  Black");    /* they are for the picture alone */
    open.press_key('h');
    EXPECT_EQ(open.words(), "");
    open.press_key(LV_KEY_DOWN);
    open.press_key(LV_KEY_RIGHT);
    open.press_key(LV_KEY_LEFT);
    open.press_key('H');
    EXPECT_EQ(open.words(), "02/13  White");
    open.press_key(LV_KEY_ESC);
    open.press_key('h');
    open.press_key(LV_KEY_ESC);
    EXPECT_EQ(open.closer.times_asked, 2);
}

TEST(display_test_button_of_the_board_leaves_the_panel_as_it_is)
{
    OpenPanel<Board::S3> open;
    EXPECT_TRUE(open.press_button(ButtonPress::Click));
    EXPECT_EQ(open.words(), "02/13  White");
    open.tap(HIDE, BUTTONS_Y);
    open.press_button(ButtonPress::Click);
    EXPECT_EQ(open.words(), "");
    open.tap(X, Y);
    EXPECT_EQ(open.words(), "03/13  Red");
    open.press_button(ButtonPress::LongPress);
    EXPECT_EQ(open.closer.times_asked, 1);
}
#endif /* LVGL_HOST_TEST */
