#if defined(LVGL_HOST_TEST)
/**
 * @file  leaving_question_left_alone_test.cpp
 * @brief The question before the watch ends when nobody answers it.
 */
#include "scripted_power.h"

namespace {

constexpr uint32_t UNANSWERED_MS = 60 * 1000;

struct LeftAlone : WatchToLeave {
    LeftAlone()
    {
        recording.emplace(RunningWork::Recording);
        leave(Leaving::Restart);
    }
    bool is_asking() const { return shown() != ""; }

    std::optional<WorkInProgress> recording, update;
};

}   // namespace

TEST(leaving_question_is_given_up_after_a_minute_and_gives_the_light_back)
{
    LeftAlone watch;
    watch.screen.run(UNANSWERED_MS - 2000);
    EXPECT_TRUE(watch.is_asking());
    EXPECT_FALSE(display_may_go_dark());
    watch.screen.run(2000);
    EXPECT_FALSE(watch.is_asking());
    EXPECT_TRUE(display_may_go_dark());
    EXPECT_EQ(watch.story(), "");
    EXPECT_TRUE(watch.is_the_encoder_here());
}

TEST(leaving_question_stays_for_a_minute_after_every_touch_turn_and_change)
{
    LeftAlone watch;
    const auto still_asks_after = [&](const char *what, const std::function<void()> &happens) {
        watch.screen.run(UNANSWERED_MS - 5000);
        happens();
        watch.screen.run(50);
        EXPECT_EQ(std::string(watch.is_asking() ? "" : what), "");
    };
    still_asks_after("a tap on the text", [&] { watch.tap(find_text(lv_layer_top(), "A recording is still running and will be cut off.")); });
    still_asks_after("another one there", [&] { watch.tap(find_text(lv_layer_top(), "A recording is still running and will be cut off.")); });
    still_asks_after("a turn", [&] { watch.screen.encoder.turned = 1; });
    still_asks_after("new work", [&] { watch.update.emplace(RunningWork::Update); watch.screen.run(300); });
    still_asks_after("the end of it", [&] { watch.update.reset(); watch.recording.reset(); watch.screen.run(3000); });
    still_asks_after("nothing", [] {});
    watch.screen.run(5000);
    EXPECT_FALSE(watch.is_asking());
}

TEST(leaving_question_that_is_gone_without_an_answer_gives_the_light_back)
{
    LeftAlone watch;
    lv_msgbox_close(lv_obj_get_child(lv_obj_get_child(lv_layer_top(), -1), 0));
    watch.screen.run(300);
    EXPECT_FALSE(watch.is_asking());
    EXPECT_TRUE(display_may_go_dark());
    EXPECT_EQ(watch.story(), "");
}

#endif /* LVGL_HOST_TEST */
