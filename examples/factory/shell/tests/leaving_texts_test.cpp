#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  leaving_texts_test.cpp
 * @brief What the watch says before it goes off, restarts or sleeps, on each kind of board.
 */
#include "shell/leaving_texts.h"
#include "tools/host_test.h"

#include <initializer_list>

namespace {

constexpr PowerOffKind ALL_KINDS[] = { PowerOffKind::Shutdown, PowerOffKind::ShipMode, PowerOffKind::DeepSleep };

std::string cut_off(std::initializer_list<RunningWork> works)
{
    WorkSet running;
    for (const RunningWork work : works) running.add(work);
    return what_is_cut_off(running);
}

void expect_last_words(Leaving how, PowerOffKind kind, const char *text, uint32_t shown_ms)
{
    EXPECT_EQ(std::string(last_words(how, kind).text), text);
    EXPECT_EQ(last_words(how, kind).shown_ms, shown_ms);
}

void expect_warning(Leaving how, PowerOffKind kind, const char *title, const char *button)
{
    EXPECT_EQ(std::string(warning_words(how, kind).title), title);
    EXPECT_EQ(std::string(warning_words(how, kind).leave_anyway), button);
}

}   // namespace

TEST(leaving_last_screen_says_what_the_board_does)
{
    expect_last_words(Leaving::PowerOff, PowerOffKind::Shutdown, "Powering off...", 1000);
    expect_last_words(Leaving::PowerOff, PowerOffKind::ShipMode, "Entering ship mode...", 600);
    expect_last_words(Leaving::PowerOff, PowerOffKind::DeepSleep, "Entering deep sleep...", 600);
    for (const PowerOffKind kind : ALL_KINDS) {
        expect_last_words(Leaving::Restart, kind, "Restarting...", 300);
        expect_last_words(Leaving::Sleep, kind, "Going to sleep...", 500);
    }
}

TEST(leaving_question_names_what_the_person_asked_for)
{
    expect_warning(Leaving::PowerOff, PowerOffKind::Shutdown, "Power off now?", "Power off anyway");
    expect_warning(Leaving::PowerOff, PowerOffKind::ShipMode, "Ship mode now?", "Ship mode anyway");
    expect_warning(Leaving::PowerOff, PowerOffKind::DeepSleep, "Power off now?", "Power off anyway");
    for (const PowerOffKind kind : ALL_KINDS) {
        expect_warning(Leaving::Restart, kind, "Restart now?", "Restart anyway");
        expect_warning(Leaving::Sleep, kind, "Sleep now?", "Sleep anyway");
    }
}

TEST(leaving_question_names_everything_that_runs)
{
    EXPECT_EQ(cut_off({ RunningWork::Update }), "An update is still running and will be cut off.");
    EXPECT_EQ(cut_off({ RunningWork::Transfer }), "A file transfer is still running and will be cut off.");
    EXPECT_EQ(cut_off({ RunningWork::Recording }), "A recording is still running and will be cut off.");
    EXPECT_EQ(cut_off({ RunningWork::Recording, RunningWork::Update }), "An update and a recording are still running and will be cut off.");
    EXPECT_EQ(cut_off({ RunningWork::Update, RunningWork::Transfer, RunningWork::Recording }),
              "An update, a file transfer and a recording are still running and will be cut off.");
}

TEST(leaving_toast_says_what_a_second_hold_does)
{
    const auto text = [](Leaving how, PowerOffKind kind) { return std::string(hold_again_text(how, kind)); };
    EXPECT_EQ(text(Leaving::PowerOff, PowerOffKind::Shutdown), "Something is still running\nand will be cut off.\nHold again to power off.");
    EXPECT_EQ(text(Leaving::PowerOff, PowerOffKind::ShipMode), "Something is still running\nand will be cut off.\nHold again for ship mode.");
    EXPECT_EQ(text(Leaving::PowerOff, PowerOffKind::DeepSleep), "Something is still running\nand will be cut off.\nHold again to power off.");
    for (const PowerOffKind kind : ALL_KINDS) {
        EXPECT_EQ(text(Leaving::Restart, kind), "Something is still running\nand will be cut off.\nHold again to restart.");
        EXPECT_EQ(text(Leaving::Sleep, kind), "Something is still running\nand will be cut off.\nHold again to sleep.");
    }
}

TEST(leaving_message_says_why_the_watch_is_still_on)
{
    EXPECT_EQ(std::string(still_on_words(PowerOffKind::ShipMode).text), "Disconnect USB-C, then try again.");
    for (const PowerOffKind kind : { PowerOffKind::Shutdown, PowerOffKind::DeepSleep }) {
        EXPECT_EQ(std::string(still_on_words(kind).title), "Still on");
        EXPECT_EQ(std::string(still_on_words(kind).text), "It could not switch off. Try again.");
    }
}

#endif /* LIFECYCLE_HOST_TEST */
