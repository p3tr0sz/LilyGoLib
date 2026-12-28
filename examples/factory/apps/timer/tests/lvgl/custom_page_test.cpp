#if defined(LVGL_HOST_TEST)
/**
 * @file  custom_page_test.cpp
 * @brief A length of one's own, picked with three wheels.
 */
#include "open_timer.h"
#include "tools/host_test.h"

using namespace timer;

TEST(custom_length_begins_at_five_minutes_and_then_at_the_newest_one)
{
    OpenTimer first;
    first.app.open_custom();
    EXPECT_TRUE(find_text(first.app.custom_page(), "Custom timer") != nullptr);
    EXPECT_EQ(first.app.wheels(), "0:5:0");
    first.close();
    OpenWithRecent<3910, 45> later;
    later.app.open_custom();
    EXPECT_EQ(later.app.wheels(), "1:5:10");
}

TEST(custom_length_can_be_anything_up_to_a_day)
{
    static const struct { uint32_t hours, minutes, seconds; const char *time; } CASES[] = {
        { 0, 0, 1, "00:01" }, { 1, 0, 0, "1:00:00" }, { 23, 59, 59, "23:59:59" },
    };
    for (const auto &one : CASES) {
        OpenTimer open;
        open.app.open_custom();
        open.app.turn_wheels(one.hours, one.minutes, one.seconds);
        open.app.tap(open.app.play_pill());
        EXPECT_EQ(open.app.time(), one.time);
        EXPECT_EQ(open.countdown.remembered.size(), 1u);
        EXPECT_TRUE(open.app.felt == std::vector<Feedback>{ Feedback::Start });
        open.app.run(300);
        EXPECT_FALSE(open.app.is_custom_open());
    }
}

TEST(custom_length_that_is_a_preset_is_not_remembered)
{
    OpenTimer open;
    open.app.open_custom();
    open.app.tap(open.app.play_pill());
    EXPECT_EQ(open.app.time(), "05:00");
    EXPECT_TRUE(open.countdown.remembered.empty());
}

TEST(custom_length_of_nothing_is_refused_with_a_word_and_the_page_stays)
{
    OpenTimer open;
    open.app.open_custom();
    open.app.turn_wheels(0, 0, 0);
    open.app.tap(open.app.play_pill());
    open.app.run(300);
    EXPECT_TRUE(open.app.is_custom_open());
    EXPECT_TRUE(find_text(lv_layer_top(), "Pick a time first") != nullptr);
    EXPECT_TRUE(open.countdown.state() == CountdownState::Idle);
    EXPECT_TRUE(open.app.felt.empty());
    open.app.turn_wheels(0, 0, 2);
    open.app.tap(open.app.play_pill());
    EXPECT_EQ(open.app.time(), "00:02");
}

TEST(custom_length_that_is_left_starts_and_remembers_nothing)
{
    OpenTimer open;
    open.app.open_custom();
    open.app.turn_wheels(0, 2, 0);
    go_back();
    open.app.run(300);
    EXPECT_FALSE(open.app.is_custom_open());
    EXPECT_TRUE(open.app.shows_lengths());
    EXPECT_TRUE(open.countdown.state() == CountdownState::Idle);
    EXPECT_TRUE(open.countdown.remembered.empty());
    open.app.open_custom();
    EXPECT_EQ(open.app.wheels(), "0:5:0");
}

/* The words of the wheels are made anew each time, and none of it may be thrown through LVGL. */
TEST(custom_page_without_memory_does_not_open_and_says_so)
{
    OpenTimer open;
    lv_obj_t *const pill = open.app.button("Custom");
    lv_obj_scroll_to_view_recursive(pill, LV_ANIM_OFF);
    {
        LvglShortage enough_for_a_message;
        enough_for_a_message.allow(16 * 1024);
        lv_obj_send_event(pill, LV_EVENT_CLICKED, nullptr);
        EXPECT_EQ(enough_for_a_message.refused(), 0);
        EXPECT_TRUE(find_text(lv_layer_top(), "Not enough memory") != nullptr);
    }
    EXPECT_FALSE(open.app.is_custom_open());
    open.app.open_custom();
    EXPECT_EQ(open.app.wheels(), "0:5:0");
}
#endif /* LVGL_HOST_TEST */
