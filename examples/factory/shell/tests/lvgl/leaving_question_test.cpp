#if defined(LVGL_HOST_TEST)
/**
 * @file  leaving_question_test.cpp
 * @brief With LVGL's own events: the question when something runs that would be cut off, and what comes of each answer.
 */
#include "scripted_power.h"

#include "shell/leaving_texts.h"

namespace {

constexpr char RECORDING[] = "Restart now?|A recording is still running and will be cut off.|Restart anyway|Cancel|";
constexpr char UPDATE_TOO[] = "Restart now?|An update and a recording are still running and will be cut off.|Restart anyway|Cancel|";
constexpr char FINISHED[] = "Restart now?|It has finished. Nothing will be cut off.|Restart anyway|Cancel|";
constexpr char RESTARTED[] = " save 300ms restart";

struct AskedWatch : WatchToLeave {
    AskedWatch()
    {
        recording.emplace(RunningWork::Recording);
        leave(Leaving::Restart);
    }
    std::optional<WorkInProgress> recording, update;
};

}   // namespace

TEST(leaving_asks_while_something_runs_and_keeps_the_display_lit_for_the_answer)
{
    AskedWatch watch;
    EXPECT_EQ(watch.shown(), RECORDING);
    EXPECT_EQ(watch.story(), "");
    EXPECT_FALSE(display_may_go_dark());
    EXPECT_EQ(word_on(focused_by_keys()), "Cancel");
}

TEST(leaving_is_given_up_with_cancel_and_by_going_back)
{
    AskedWatch watch;
    watch.answer("Cancel");
    EXPECT_EQ(watch.shown(), "");
    EXPECT_TRUE(display_may_go_dark());
    watch.leave(Leaving::PowerOff);
    go_back();
    watch.screen.run(50);
    EXPECT_EQ(watch.shown(), "");
    EXPECT_EQ(watch.story(), "");
    EXPECT_TRUE(watch.is_the_encoder_here());
}

TEST(leaving_goes_on_when_the_person_wants_it_anyway)
{
    AskedWatch watch;
    watch.answer("Restart anyway");
    EXPECT_EQ(watch.story(), RESTARTED);
    EXPECT_EQ(s_power.on_top, "Restarting...|");
    EXPECT_TRUE(display_may_go_dark());
}

TEST(leaving_question_does_not_take_a_second_tap_for_an_answer)
{
    WatchToLeave watch;
    const WorkInProgress recording(RunningWork::Recording);
    watch.leaving.leave(Leaving::Restart);
    watch.screen.run(100);
    watch.answer("Restart anyway");
    EXPECT_EQ(watch.shown(), RECORDING);
    watch.answer("Restart anyway");
    EXPECT_EQ(watch.story(), RESTARTED);
}

TEST(leaving_asks_again_for_what_started_while_the_question_was_open)
{
    AskedWatch watch;
    watch.update.emplace(RunningWork::Update);
    watch.answer("Restart anyway");             /* before the timer has looked */
    EXPECT_EQ(watch.shown(), UPDATE_TOO);
    EXPECT_EQ(watch.story(), "");
    watch.answer("Restart anyway");
    EXPECT_EQ(watch.story(), RESTARTED);
}

TEST(leaving_question_names_new_work_and_a_finger_on_its_button_does_not_accept_that)
{
    AskedWatch watch;
    const lv_point_t button = middle_of(watch.button_of("Restart anyway"));
    watch.screen.press(watch.screen.finger, button.x, button.y);
    watch.update.emplace(RunningWork::Update);
    watch.screen.run(300);
    EXPECT_EQ(watch.shown(), UPDATE_TOO);
    watch.screen.lift(watch.screen.finger);
    watch.screen.run(50);
    EXPECT_EQ(watch.shown(), UPDATE_TOO);
    EXPECT_EQ(watch.story(), "");
}

TEST(leaving_takes_its_last_screen_away_for_what_started_under_it_and_asks)
{
    AskedWatch watch;
    s_while_waiting = [&] { watch.update.emplace(RunningWork::Update); };
    watch.answer("Restart anyway");
    EXPECT_EQ(watch.story(), " save 300ms");
    EXPECT_EQ(watch.shown(), UPDATE_TOO);       /* and nothing of the last screen */
    s_while_waiting = [] {};
    watch.answer("Restart anyway");
    EXPECT_EQ(watch.story(), std::string(" save 300ms") + RESTARTED);
}

TEST(leaving_says_that_all_has_finished_and_waits_for_the_answer)
{
    AskedWatch watch;
    watch.recording.reset();
    watch.screen.run(1500);
    EXPECT_EQ(watch.shown(), RECORDING);
    watch.screen.run(1000);
    EXPECT_EQ(watch.shown(), FINISHED);
    watch.screen.run(10 * 1000);
    EXPECT_EQ(watch.shown(), FINISHED);
    EXPECT_EQ(watch.story(), "");
    EXPECT_FALSE(display_may_go_dark());
    watch.answer("Restart anyway");
    EXPECT_EQ(watch.story(), RESTARTED);
}

TEST(leaving_does_not_call_a_gap_between_two_files_the_end)
{
    AskedWatch watch;
    for (int file = 0; file < 5; file++) {
        watch.recording.reset();
        watch.screen.run(1500);
        EXPECT_EQ(watch.shown(), RECORDING);
        watch.recording.emplace(RunningWork::Recording);
        watch.screen.run(500);
        EXPECT_EQ(watch.shown(), RECORDING);
    }
}

TEST(leaving_takes_back_that_all_has_finished_when_work_starts_again)
{
    AskedWatch watch;
    watch.recording.reset();
    watch.screen.run(3000);
    EXPECT_EQ(watch.shown(), FINISHED);
    watch.recording.emplace(RunningWork::Recording);
    watch.answer("Restart anyway");             /* it was promised that nothing would be cut off */
    EXPECT_EQ(watch.story(), "");
    EXPECT_EQ(watch.shown(), RECORDING);
    watch.recording.reset();
    watch.screen.run(3000);
    watch.recording.emplace(RunningWork::Recording);
    watch.screen.run(300);
    EXPECT_EQ(watch.shown(), RECORDING);
}

TEST(leaving_asks_about_the_last_wish_only)
{
    AskedWatch watch;
    watch.leave(Leaving::Sleep);
    EXPECT_EQ(messages_open(), 1u);
    watch.answer("Sleep anyway");
    EXPECT_EQ(watch.story(), " save 500ms sleep");
    watch.leave(Leaving::PowerOff);
    watch.recording.reset();
    watch.leave(Leaving::Restart);              /* nothing to ask any more */
    EXPECT_EQ(watch.shown(), "Restarting...|");
}

TEST(leaving_question_outlives_the_page_it_was_asked_from)
{
    AskedWatch watch;
    watch.close([] {});                     /* as the shell closes an app from outside */
    watch.screen.run(500);
    EXPECT_EQ(watch.shown(), RECORDING);
    watch.answer("Restart anyway");
    EXPECT_EQ(watch.story(), RESTARTED);
    ui_set_default_group(watch.screen.group);       /* as the shell does for its launcher */
}

TEST(leaving_without_memory_for_the_question_keeps_the_watch_on)
{
    WatchToLeave watch;
    const WorkInProgress recording(RunningWork::Recording);
    {
        LvglShortage shortage;
        watch.leaving.leave(Leaving::PowerOff);
        EXPECT_EQ(shortage.refused(), 0);
    }
    watch.screen.run(1000);
    EXPECT_EQ(watch.story(), "");
    EXPECT_TRUE(display_may_go_dark());
}

#endif /* LVGL_HOST_TEST */
