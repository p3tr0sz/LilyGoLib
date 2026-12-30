#if defined(LVGL_HOST_TEST)
/**
 * @file  leaving_question_left_alone_test.cpp
 * @brief The question before the watch ends when nobody answers it: something comes over it, the display goes dark, it is
 *        gone, or nobody is there.
 */
#include "scripted_power.h"

#include "ui_kit/message_view.h"

namespace {

constexpr char RECORDING[] = "Restart now?|A recording is still running and will be cut off.|Restart anyway|Cancel|";
constexpr char UPDATE_TOO[] = "Restart now?|An update and a recording are still running and will be cut off.|Restart anyway|Cancel|";
constexpr char FINISHED[] = "Restart now?|It has finished. Nothing will be cut off.|Restart anyway|Cancel|";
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

/* As a ringing alarm, the power menu, or what takes the touches of a dark display. */
OwnedObject cover_on(lv_obj_t *layer)
{
    lv_obj_t *const cover = lv_obj_create(layer);
    lv_obj_remove_style_all(cover);
    lv_obj_set_size(cover, LV_PCT(100), LV_PCT(100));
    return OwnedObject(cover);
}

}   // namespace

TEST(leaving_question_under_something_else_waits_with_new_work_until_it_is_seen_again)
{
    for (lv_obj_t *const layer : { lv_layer_top(), lv_layer_sys() }) {
        LeftAlone watch;
        const uint32_t shown_before = ui_messages_shown();          /* one more would light a dark display */
        OwnedObject cover = cover_on(layer);
        watch.update.emplace(RunningWork::Update);
        watch.screen.run(5000);
        EXPECT_EQ(watch.shown(), RECORDING);
        EXPECT_EQ(ui_messages_shown(), shown_before);
        if (layer == lv_layer_top()) EXPECT_TRUE(lv_obj_get_child(layer, -1) == cover.get());
        cover.reset();
        watch.screen.run(300);
        EXPECT_EQ(watch.shown(), UPDATE_TOO);
    }
}

TEST(leaving_question_says_what_is_true_once_it_is_seen_again)
{
    LeftAlone watch;
    OwnedObject cover = cover_on(lv_layer_top());
    watch.recording.reset();
    watch.screen.run(5000);
    cover.reset();
    watch.screen.run(1500);
    EXPECT_EQ(watch.shown(), RECORDING);            /* it may be the gap between two files */
    watch.screen.run(1000);
    EXPECT_EQ(watch.shown(), FINISHED);
}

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

TEST(leaving_question_is_given_up_under_something_else_too)
{
    LeftAlone watch;
    const OwnedObject cover = cover_on(lv_layer_sys());
    watch.screen.run(UNANSWERED_MS);
    EXPECT_FALSE(watch.is_asking());
    EXPECT_TRUE(display_may_go_dark());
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
