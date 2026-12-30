#if defined(LVGL_HOST_TEST)
/**
 * @file  leaving_without_memory_test.cpp
 * @brief A watch that has no memory to ask whether to cut something off: the second hold ends it if there is still none, or
 *        nothing would.
 */
#include "core/memory/tests/allocation_control.h"
#include "scripted_power.h"

namespace {

constexpr char HOLD_AGAIN[] = "Something is still running\nand will be cut off.\nHold again to restart.";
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
    watch.hold_with(0, Leaving::Restart);
    EXPECT_EQ(watch.story(), " save 300ms restart");
}

/* The person may not have seen a word yet: there was no memory for the toast either. */
TEST(leaving_asks_with_the_second_hold_when_there_is_memory_again)
{
    for (const size_t before : { size_t(0), FOR_A_TOAST }) {
        Recording watch;
        watch.hold_with(before, Leaving::PowerOff);
        watch.screen.run(1000);
        watch.leave(Leaving::PowerOff);
        EXPECT_EQ(watch.story(), "");
        EXPECT_TRUE(watch.shown().find("Power off now?") != std::string::npos);
        watch.answer("Power off anyway");
        EXPECT_EQ(watch.story(), " save 1000ms off");
    }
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
    watch.hold_with(FOR_A_TOAST, Leaving::Restart);
    EXPECT_EQ(watch.story(), "");
    EXPECT_EQ(watch.shown(), std::string(HOLD_AGAIN) + "|");
}

TEST(leaving_without_memory_says_so_for_long_enough_and_on_each_display)
{
    for (const Board board : ALL_BOARDS) {
        Recording watch;
        const OnBoard on(board);
        watch.hold_with(FOR_A_TOAST, Leaving::Restart);
        watch.screen.run(3500);
        lv_obj_t *const text = find_text(lv_layer_top(), HOLD_AGAIN);
        EXPECT_TRUE(text != nullptr);
        if (!text) continue;
        lv_area_t area;
        lv_obj_get_coords(lv_obj_get_parent(text), &area);
        EXPECT_TRUE(area.x1 >= 0 && area.x2 < lv_display_get_horizontal_resolution(nullptr));
        EXPECT_TRUE(area.y1 >= 0);
        watch.screen.run(1000);
        EXPECT_EQ(watch.shown(), "");
    }
}

TEST(leaving_without_memory_for_another_wish_says_so_first)
{
    Recording watch;
    watch.hold_with(FOR_A_TOAST, Leaving::Restart);
    watch.screen.run(1000);
    watch.hold_with(FOR_A_TOAST, Leaving::Sleep);
    EXPECT_EQ(watch.story(), "");
    EXPECT_TRUE(watch.shown().find("Hold again to sleep.") != std::string::npos);
    watch.hold_with(FOR_A_TOAST, Leaving::Sleep);
    EXPECT_EQ(watch.story(), " save 500ms sleep");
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
    watch.screen.run(5000);
    EXPECT_EQ(watch.shown(), "");
    watch.hold_with(FOR_A_TOAST, Leaving::Restart);
    EXPECT_EQ(watch.story(), " save 300ms restart");
}

/* The question was answered, but something else began under the last screen. */
TEST(leaving_without_memory_to_ask_after_the_answer_says_so)
{
    Recording watch;
    watch.leave(Leaving::Restart);
    std::optional<WorkInProgress> update;
    std::optional<LvglShortage> shortage;
    s_while_waiting = [&] {
        update.emplace(RunningWork::Update);
        shortage.emplace();
        shortage->allow(FOR_A_TOAST);
    };
    watch.answer("Restart anyway");
    shortage.reset();
    EXPECT_EQ(watch.story(), " save 300ms");
    EXPECT_EQ(watch.shown(), std::string(HOLD_AGAIN) + "|");
}

#endif /* LVGL_HOST_TEST */
