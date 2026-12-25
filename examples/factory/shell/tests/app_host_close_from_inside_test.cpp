#if defined(LIFECYCLE_HOST_TEST)
/* Rule 2 of "Closing an app: specification" in docs/next-step-sd-apps-and-memory.md: an app is never destroyed
 * while its own code runs, wherever that asks for the close. */
#include "scripted_app.h"
#include "tools/host_test.h"

TEST(close_rule_2_never_while_build_back_or_news_runs)
{
    Watch watch;
    const auto close = [&] {
        watch.host.close();
        watch.host.close_old_app();
        EXPECT_EQ(times_traced("destroyed"), 0u);
    };
    s_script.on_build = close;
    watch.host.open(watch.app);
    watch.stage.run_jobs();
    EXPECT_EQ(times_traced("shown"), 0u);
    expect_each_step_once();

    trace().clear();
    s_script = Script();
    s_script.on_back = [&] { close(); return true; };
    watch.host.open(watch.app);
    press_back();
    watch.stage.run_jobs();
    expect_each_step_once();

    trace().clear();
    s_script = Script();
    s_script.on_news = close;
    watch.host.open(watch.app);
    watch.host.screen_off();
    watch.stage.run_jobs();
    expect_each_step_once();
}

TEST(close_rule_2_asked_at_once_by_a_back_that_was_handled_closes_the_app)
{
    Watch watch;
    s_script.on_back = [&] {
        watch.host.close_old_app();
        EXPECT_EQ(times_traced("destroyed"), 0u);
        return true;
    };
    watch.host.open(watch.app);
    trace().clear();
    press_back();
    expect_each_step_once();
    EXPECT_TRUE(watch.host.current_app() == nullptr);
}

TEST(close_rule_2_asked_twice_at_once_by_a_back_that_was_handled_closes_once)
{
    Watch watch;
    s_script.on_back = [&] {
        watch.host.close_old_app();
        watch.host.close_old_app();
        EXPECT_EQ(times_traced("destroyed"), 0u);
        return true;
    };
    watch.host.open(watch.app);
    trace().clear();
    press_back();
    expect_each_step_once();
}

TEST(close_rule_2_asked_by_news_during_build_waits_for_build)
{
    Watch watch;
    s_script.on_news = [&] { watch.host.close_old_app(); };
    s_script.on_build = [&] {
        watch.host.theme_changed();
        EXPECT_EQ(times_traced("destroyed"), 0u);
    };
    watch.host.open(watch.app);
    EXPECT_EQ(times_traced("shown"), 0u);
    expect_each_step_once();
}

TEST(close_rule_2_asked_in_build_after_news_waits_for_build)
{
    Watch watch;
    s_script.on_build = [&] {
        watch.host.theme_changed();
        watch.host.close_old_app();
        EXPECT_EQ(times_traced("destroyed"), 0u);
    };
    watch.host.open(watch.app);
    expect_each_step_once();
}

TEST(close_rule_2_asked_by_news_closes_once_the_news_is_over)
{
    Watch watch;
    s_script.on_news = [&] {
        watch.host.close_old_app();             /* alone: close() as well would hide that this was forgotten */
        EXPECT_EQ(times_traced("destroyed"), 0u);
    };
    watch.host.open(watch.app);
    watch.host.screen_off();
    expect_each_step_once();
}

TEST(close_rule_2_request_from_the_destructor_does_nothing)
{
    Watch watch;
    s_script.on_destroy = [&] {
        watch.host.close();
        watch.host.close_old_app();
    };
    watch.host.open(watch.app);
    trace().clear();
    press_back();
    watch.stage.run_jobs();
    EXPECT_TRUE(trace() == (Trace{ "back", "freed reserve", "page released", "destroyed", "page gone", "resources back", "launcher" }));
    s_script = Script();
    EXPECT_TRUE(watch.host.open(watch.app));
    EXPECT_EQ(times_traced("shown"), 1u);
}

TEST(close_rule_2_request_while_the_page_is_released_does_nothing)
{
    Watch watch;
    bool opened = true;
    s_while_releasing = [&] {
        EXPECT_EQ(times_traced("destroyed"), 0u);
        s_closer->close();
        watch.host.close_old_app();
        press_back();
        opened = watch.host.open(watch.app);
    };
    watch.host.open(watch.app);
    trace().clear();
    watch.host.close();
    watch.stage.run_jobs();
    EXPECT_FALSE(opened);
    EXPECT_TRUE(trace() == CLOSED);
    s_while_releasing = [] {};
    watch.host.open(watch.app);
    trace().clear();
    watch.stage.run_jobs();                 /* what was asked then belonged to the app that is gone */
    EXPECT_TRUE(trace().empty());
}

TEST(closer_asked_from_the_destructor_does_nothing)
{
    Watch watch;
    s_script.on_destroy = [] { s_closer->close(); };
    watch.host.open(watch.app);
    trace().clear();
    watch.host.close();
    watch.stage.run_jobs();
    watch.stage.run_jobs();
    EXPECT_TRUE(trace() == CLOSED);
}
#endif
