#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  app_host_covered_test.cpp
 * @brief Presses of the board's buttons while something lies over the open app, and just after.
 */
#include "scripted_app.h"

namespace {

uint32_t s_now = 0;

/* An app with every ability is open, and nothing is traced yet. */
struct CoveredWatch {
    CoveredWatch()
    {
        s_now = UINT32_MAX - 100;           /* the clock starts again at 0 on the way */
        s_script = Script();
        host.open(app);
        trace().clear();
        pass_after(0);
    }
    ~CoveredWatch() { s_script = Script(); }

    void click() { host.note_button(AppButton::Boot, ButtonPress::Click); }
    void pass_after(uint32_t milliseconds)
    {
        s_now += milliseconds;
        host.pass_buttons_on();
    }

    FakeStage stage;
    FakeHeap heap;
    AppHost host{ stage, heap, NO_APPS, [] { return s_now; } };
    const AppDescription app = app_with(create_with_every_ability);
};

const Trace ONE_CLICK = { "Boot click" };

}   // namespace

TEST(host_covered_app_hears_no_press_and_gets_none_later)
{
    CoveredWatch watch;
    watch.stage.is_app_covered = true;
    watch.click();
    watch.host.note_button(AppButton::Boot, ButtonPress::LongPress);
    watch.host.note_button(AppButton::Power, ButtonPress::Click);
    watch.pass_after(5);
    watch.stage.is_app_covered = false;
    watch.pass_after(5);
    watch.pass_after(1000);
    EXPECT_TRUE(trace().empty());
    watch.click();
    watch.pass_after(5);
    EXPECT_TRUE(trace() == ONE_CLICK);
}

TEST(host_press_under_a_cover_that_is_gone_when_it_is_passed_on_is_for_nobody)
{
    CoveredWatch watch;
    watch.stage.is_app_covered = true;
    watch.pass_after(5);
    watch.click();
    watch.stage.is_app_covered = false;
    watch.pass_after(5);
    EXPECT_TRUE(trace().empty());
}

/* The press took the cover away, and is known to be a click only once it can be no double click. */
TEST(host_click_that_took_the_cover_away_is_not_for_the_app)
{
    CoveredWatch watch;
    watch.stage.is_app_covered = true;
    watch.pass_after(5);
    watch.stage.is_app_covered = false;
    for (int passed = 0; passed < 300; passed += 5) watch.pass_after(5);
    watch.click();
    watch.pass_after(5);
    EXPECT_TRUE(trace().empty());
    watch.pass_after(195);
    watch.click();
    watch.pass_after(0);
    EXPECT_TRUE(trace() == ONE_CLICK);
}

TEST(host_app_that_shows_a_message_on_a_press_does_not_hear_the_next_one)
{
    CoveredWatch watch;
    s_script.on_button = [&] { return watch.stage.is_app_covered = true; };
    watch.click();
    watch.click();
    watch.pass_after(5);
    EXPECT_TRUE(trace() == ONE_CLICK);
}

TEST(host_app_opened_after_a_covered_one_hears_the_buttons)
{
    CoveredWatch watch;
    watch.stage.is_app_covered = true;
    watch.pass_after(5);
    watch.host.close_old_app();
    watch.stage.is_app_covered = false;
    s_now += 1000;
    watch.host.open(watch.app);
    trace().clear();
    watch.click();
    watch.pass_after(5);
    EXPECT_TRUE(trace() == ONE_CLICK);
}
#endif
