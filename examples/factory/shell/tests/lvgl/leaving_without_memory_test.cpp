#if defined(LVGL_HOST_TEST)
/**
 * @file  leaving_without_memory_test.cpp
 * @brief A watch that has no memory to ask whether to cut something off: the second hold ends it, or nothing would.
 */
#include "core/memory/tests/allocation_control.h"
#include "scripted_power.h"

namespace {

constexpr char HOLD_AGAIN[] = "Not enough memory to ask.\nHold again to restart.";
constexpr size_t FOR_A_TOAST = 12 * 1024;           /* and not for the question */

struct Recording : WatchToLeave {
    WorkInProgress recording{ RunningWork::Recording };

    void hold_with(size_t memory, Leaving how)
    {
        LvglShortage shortage;
        shortage.allow(memory);
        leaving.leave(how);
        EXPECT_EQ(shortage.refused(), 0);
    }
};

}   // namespace

TEST(leaving_without_memory_for_the_question_says_so_and_the_second_hold_goes_through)
{
    Recording watch;
    watch.hold_with(FOR_A_TOAST, Leaving::Restart);
    EXPECT_EQ(watch.story(), "");
    EXPECT_EQ(watch.shown(), std::string(HOLD_AGAIN) + "|");
    EXPECT_TRUE(display_may_go_dark());
    watch.screen.run(3000);
    watch.hold_with(FOR_A_TOAST, Leaving::Restart);
    EXPECT_EQ(watch.story(), " save 300ms restart");
}

TEST(leaving_without_memory_for_a_toast_either_goes_through_with_the_second_hold)
{
    Recording watch;
    watch.hold_with(0, Leaving::PowerOff);
    EXPECT_EQ(watch.shown(), "");
    EXPECT_EQ(watch.story(), "");
    watch.screen.run(1000);
    watch.hold_with(0, Leaving::PowerOff);
    EXPECT_EQ(watch.story(), " save 1000ms off");
}

TEST(leaving_without_memory_for_the_words_of_the_question_is_the_same)
{
    Recording watch;
    {
        const NoMemory at_all(0);
        watch.leaving.leave(Leaving::Restart);
    }
    EXPECT_EQ(watch.story(), "");
    EXPECT_EQ(watch.shown(), std::string(HOLD_AGAIN) + "|");
    watch.leave(Leaving::Restart);
    EXPECT_EQ(watch.story(), " save 300ms restart");
}

TEST(leaving_asks_as_usual_when_the_second_hold_is_for_something_else_or_comes_late)
{
    Recording watch;
    watch.hold_with(FOR_A_TOAST, Leaving::Restart);
    watch.leave(Leaving::Sleep);
    EXPECT_TRUE(watch.shown().find("Sleep now?") != std::string::npos);
    watch.answer("Cancel");
    watch.leave(Leaving::Restart);              /* the hold in between was not the second one */
    EXPECT_EQ(watch.story(), "");
    watch.answer("Cancel");
    watch.hold_with(FOR_A_TOAST, Leaving::Restart);
    watch.screen.run(10 * 1000);
    watch.leave(Leaving::Restart);
    EXPECT_EQ(watch.story(), "");
    EXPECT_TRUE(watch.shown().find("Restart now?") != std::string::npos);
}

/* The old question does not name all, so it goes, and the person is told once. */
TEST(leaving_without_memory_to_ask_anew_takes_the_question_away_and_says_so)
{
    Recording watch;
    watch.leave(Leaving::Restart);
    const WorkInProgress update(RunningWork::Update);
    {
        LvglShortage shortage;
        shortage.allow(FOR_A_TOAST);
        watch.screen.run(300);
    }
    EXPECT_EQ(watch.shown(), std::string(HOLD_AGAIN) + "|");
    EXPECT_TRUE(display_may_go_dark());
    watch.screen.run(3000);
    EXPECT_EQ(watch.shown(), "");
    watch.leave(Leaving::Restart);
    EXPECT_EQ(watch.story(), " save 300ms restart");
}

#endif /* LVGL_HOST_TEST */
