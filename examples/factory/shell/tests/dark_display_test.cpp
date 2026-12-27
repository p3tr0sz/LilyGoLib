#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  dark_display_test.cpp
 * @brief Host tests for when the display goes dark and is lit again, and in which order the watch does what that takes.
 */
#include "tools/host_test.h"

#include "shell/dark_display.h"

#include <functional>
#include <string>

namespace {

constexpr uint8_t LIT_LEVEL = 180;
constexpr uint32_t FADE_MS = 1300;

/* A watch that writes down what it is asked for, in order. Fading takes its time, as on the real one. */
class TracingStage final : public DarkStage {
public:
    void cover() override { note("cover"); }
    void uncover() override { note("uncover"); }
    void fade_out() override
    {
        note("fade out");
        now_ms += FADE_MS;
        level = 0;
    }
    void fade_in(uint8_t to) override
    {
        note("fade in");
        now_ms += FADE_MS;
        level = to;
    }
    void set_level(uint8_t to) override
    {
        note("set level");
        level = to;
    }
    void tell_app_dark() override
    {
        note("app: dark");
        on_app_dark();
    }
    void tell_app_lit() override
    {
        note("app: lit");
        on_app_lit();
    }
    void draw() override { note("draw"); }
    void note_activity() override
    {
        note("activity");
        touch();
    }

    void note(const char *what) { trace += (trace.empty() ? "" : ", ") + std::string(what); }
    void touch() { touched_ms = now_ms; }
    DisplaySigns signs() const { return { now_ms, now_ms - touched_ms, messages }; }

    std::string trace;
    uint8_t level = LIT_LEVEL;
    uint32_t now_ms = 0, touched_ms = 0, messages = 0;
    std::function<void()> on_app_dark = [] {}, on_app_lit = [] {};
};

/* Dark since a moment ago, after `idle_ms` without a touch. */
struct DarkWatch {
    explicit DarkWatch(uint32_t start_ms = 100000, uint32_t idle_ms = 30000)
    {
        stage.now_ms = start_ms;
        stage.touched_ms = start_ms - idle_ms;
        stage.messages = 3;
        display.go_dark(stage.signs(), LIT_LEVEL);
        stage.trace.clear();
    }

    bool poll_after(uint32_t ms)
    {
        stage.now_ms += ms;
        return display.light_when_wanted(stage.signs());
    }

    TracingStage stage;
    DarkDisplay display{ stage };
};

}   // namespace

TEST(dark_display_covers_the_watch_first_and_tells_the_app_last)
{
    TracingStage stage;
    DarkDisplay display(stage);
    EXPECT_FALSE(display.is_dark());
    display.go_dark(stage.signs(), LIT_LEVEL);
    EXPECT_EQ(stage.trace, "cover, fade out, app: dark");
    EXPECT_TRUE(display.is_dark());
}

TEST(dark_display_does_not_go_dark_twice)
{
    DarkWatch watch;
    watch.display.go_dark(watch.stage.signs(), 0);      /* the level it has now that it is dark */
    EXPECT_EQ(watch.stage.trace, "");
    watch.display.light_now();
    EXPECT_EQ(watch.stage.level, LIT_LEVEL);
}

TEST(dark_display_stays_dark_until_somebody_touches_the_watch)
{
    DarkWatch watch;
    for (int i = 0; i < 1000; i++) EXPECT_FALSE(watch.poll_after(200));
    EXPECT_EQ(watch.stage.trace, "");
    watch.stage.touch();
    EXPECT_TRUE(watch.poll_after(200));
    EXPECT_FALSE(watch.display.is_dark());
}

TEST(dark_display_tells_the_app_and_draws_before_the_backlight_comes_on)
{
    DarkWatch watch;
    watch.stage.touch();
    watch.poll_after(200);
    EXPECT_EQ(watch.stage.trace, "uncover, app: lit, draw, fade in, activity");
    EXPECT_EQ(watch.stage.level, LIT_LEVEL);
    EXPECT_EQ(watch.stage.signs().idle_ms, 0u);         /* the time it took to come on is no idle time */
}

/* Whatever held up the UI thread: a touch is not forgotten because it was long ago. */
TEST(dark_display_notices_a_touch_also_when_it_looks_late)
{
    DarkWatch watch;
    watch.stage.touch();
    EXPECT_TRUE(watch.poll_after(5000));
}

/* The desktop can switch it off right after a touch, and a poll follows at once. */
TEST(dark_display_does_not_take_a_touch_from_before_for_one_since)
{
    for (const uint32_t idle_ms : { 0u, 1u, 100u }) {
        DarkWatch watch(100000, idle_ms);
        for (int i = 0; i < 10; i++) EXPECT_FALSE(watch.poll_after(100));
    }
}

TEST(dark_display_goes_on_when_the_clock_wraps_around)
{
    DarkWatch watch(UINT32_MAX - 2000);
    for (int i = 0; i < 100; i++) EXPECT_FALSE(watch.poll_after(100));
    watch.stage.touch();
    EXPECT_TRUE(watch.poll_after(100));
}

TEST(dark_display_is_lit_at_once_by_a_message)
{
    DarkWatch watch;
    watch.stage.messages++;
    EXPECT_TRUE(watch.poll_after(200));
    EXPECT_EQ(watch.stage.trace, "uncover, app: lit, draw, set level, activity");
    EXPECT_EQ(watch.stage.level, LIT_LEVEL);
}

TEST(dark_display_is_lit_by_a_message_that_the_app_opens_when_it_is_told)
{
    TracingStage stage;
    DarkDisplay display(stage);
    stage.on_app_dark = [&] { stage.messages++; };
    display.go_dark(stage.signs(), LIT_LEVEL);
    stage.now_ms += 200;
    EXPECT_TRUE(display.light_when_wanted(stage.signs()));
}

TEST(dark_display_keeps_the_level_somebody_chooses_while_it_is_dark)
{
    DarkWatch watch;
    watch.display.light_at(40);
    EXPECT_EQ(watch.stage.trace, "uncover, app: lit, draw, set level, activity");
    EXPECT_EQ(watch.stage.level, 40);
    EXPECT_FALSE(watch.display.is_dark());
}

TEST(dark_display_lights_once_when_two_ask_at_the_same_time)
{
    DarkWatch watch;
    watch.stage.touch();
    watch.stage.messages++;
    watch.display.light_at(40);
    const std::string lit_once = watch.stage.trace;
    EXPECT_FALSE(watch.poll_after(0));
    watch.display.light_now();
    EXPECT_EQ(watch.stage.trace, lit_once);
    EXPECT_EQ(watch.stage.level, 40);
}

TEST(dark_display_that_is_lit_lights_nothing)
{
    TracingStage stage;
    DarkDisplay display(stage);
    display.light_now();
    display.light_at(40);
    stage.messages++;
    EXPECT_FALSE(display.light_when_wanted(stage.signs()));
    EXPECT_EQ(stage.trace, "");
}

/* An app may close when it is told, and what closes it asks for the light. */
TEST(dark_display_is_lit_once_when_the_app_closes_as_it_is_told_of_the_light)
{
    DarkWatch watch;
    bool was_dark = false;
    watch.stage.on_app_lit = [&] {
        was_dark = watch.display.is_dark();             /* so the launcher comes back without a wipe */
        watch.display.light_now();
        watch.display.light_at(40);
        watch.poll_after(0);
    };
    watch.stage.touch();
    EXPECT_TRUE(watch.poll_after(200));
    EXPECT_TRUE(was_dark);
    EXPECT_EQ(watch.stage.trace, "uncover, app: lit, draw, fade in, activity");
    EXPECT_EQ(watch.stage.level, LIT_LEVEL);
}

TEST(dark_display_can_be_lit_by_the_app_that_is_told_it_went_dark)
{
    TracingStage stage;
    DarkDisplay display(stage);
    stage.on_app_dark = [&] { display.light_now(); };
    display.go_dark(stage.signs(), LIT_LEVEL);
    EXPECT_FALSE(display.is_dark());
    EXPECT_EQ(stage.level, LIT_LEVEL);
}

TEST(dark_display_goes_dark_again_after_it_was_lit)
{
    DarkWatch watch;
    watch.display.light_at(40);
    watch.stage.now_ms += 30000;
    watch.stage.trace.clear();
    watch.display.go_dark(watch.stage.signs(), 40);
    EXPECT_EQ(watch.stage.trace, "cover, fade out, app: dark");
    EXPECT_FALSE(watch.poll_after(200));
    watch.stage.touch();
    watch.poll_after(200);
    EXPECT_EQ(watch.stage.level, 40);
}

TEST(dark_display_gives_the_level_to_the_sleep_that_follows)
{
    DarkWatch watch;
    EXPECT_EQ(watch.display.leave_unlit(), LIT_LEVEL);
    EXPECT_EQ(watch.stage.trace, "uncover");
    EXPECT_EQ(watch.stage.level, 0);
    EXPECT_FALSE(watch.display.is_dark());
}
#endif /* LIFECYCLE_HOST_TEST */
