#if defined(LIFECYCLE_HOST_TEST)
/* "Closing an app: specification" in docs/next-step-sd-apps-and-memory.md: a test for each row of its
 * table and each rule. Rule 5 is about the apps' own code and is tested there; rule 6 for old apps is
 * in old_app_adapter_test.cpp. */
#include "scripted_app.h"
#include "tools/host_test.h"

namespace {

void expect_each_step_once()
{
    for (const char *step : { "page released", "destroyed", "page gone", "resources back", "launcher" }) {
        EXPECT_EQ(times_traced(step), 1u);
    }
}

const char *const WRONG_THREAD = "close refused: not on the UI thread";

}   // namespace

TEST(close_row_open_closes_once_the_running_code_has_returned)
{
    Watch watch;
    watch.host.open(watch.app);
    trace().clear();
    watch.host.close();                     /* from a callback of the app: LVGL called it */
    EXPECT_TRUE(trace().empty());
    watch.stage.run_jobs();
    EXPECT_TRUE(trace() == CLOSED);
}

TEST(close_row_closing_does_nothing_more)
{
    Watch watch;
    watch.host.open(watch.app);
    trace().clear();
    watch.host.close();
    watch.host.close();                     /* before the first is carried out */
    watch.stage.run_jobs();
    watch.stage.run_jobs();
    EXPECT_TRUE(trace() == CLOSED);
}

TEST(close_row_no_app_open_does_nothing)
{
    Watch watch;
    watch.host.close();
    watch.host.close_old_app();
    watch.stage.run_jobs();
    EXPECT_TRUE(trace().empty());
}

TEST(close_row_already_closed_does_nothing)
{
    Watch watch;
    watch.host.open(watch.app);
    watch.host.close();
    watch.stage.run_jobs();
    trace().clear();
    watch.host.close();
    watch.host.close_old_app();
    press_back();
    watch.stage.run_jobs();
    EXPECT_TRUE(trace().empty());
}

TEST(close_row_no_app_open_leaves_the_next_app_able_to_close)
{
    Watch watch;
    watch.host.close();
    watch.stage.run_jobs();
    watch.host.open(watch.app);
    trace().clear();
    watch.host.close();
    watch.stage.run_jobs();
    EXPECT_TRUE(trace() == CLOSED);
}

TEST(close_row_closing_keeps_the_first_request_when_there_is_no_memory_for_a_second)
{
    Watch watch;
    watch.host.open(watch.app);
    trace().clear();
    watch.host.close();
    watch.stage.has_no_memory = true;
    watch.host.close();
    watch.stage.run_jobs();
    EXPECT_TRUE(trace() == CLOSED);
}

TEST(close_row_refused_without_memory_is_logged_and_works_later)
{
    Watch watch;
    watch.host.open(watch.app);
    trace().clear();
    watch.stage.has_no_memory = true;
    watch.host.close();
    watch.stage.run_jobs();
    EXPECT_TRUE(trace() == Trace{ "close refused: no memory for it" });
    trace().clear();
    watch.stage.has_no_memory = false;
    watch.host.close();
    watch.stage.run_jobs();
    EXPECT_TRUE(trace() == CLOSED);
}

TEST(close_row_refused_on_another_thread_is_logged_and_works_later)
{
    Watch watch;
    watch.host.open(watch.app);
    trace().clear();
    watch.stage.is_other_thread = true;
    watch.host.close();
    watch.host.close_old_app();
    watch.stage.run_jobs();
    EXPECT_TRUE(trace() == (Trace{ WRONG_THREAD, WRONG_THREAD }));
    trace().clear();
    watch.stage.is_other_thread = false;
    watch.host.close();
    watch.stage.run_jobs();
    EXPECT_TRUE(trace() == CLOSED);
}

TEST(close_rule_1_each_step_once_and_in_order_whichever_way_it_closes)
{
    Watch watch;
    const std::function<void()> ways[] = {
        [] { press_back(); },
        [&] { watch.host.close(); watch.stage.run_jobs(); },
        [&] { watch.host.close_old_app(); },
        [&] { watch.host.close(); press_back(); watch.stage.run_jobs(); },
    };
    for (const auto &close : ways) {
        watch.host.open(watch.app);
        trace().clear();
        close();
        if (trace().front() == "back") trace().erase(trace().begin());
        EXPECT_TRUE(trace() == CLOSED);
    }
}

TEST(close_rule_1_each_step_once_when_build_fails)
{
    Watch watch;
    s_script.on_build = [&] {
        watch.host.close();
        watch.host.close_old_app();
        throw std::bad_alloc();
    };
    watch.host.open(watch.app);
    watch.stage.run_jobs();
    EXPECT_TRUE(trace() == (Trace{ "resources for sample", "before sample", "page Sample", "build",
                                   "page released", "destroyed", "page gone", "area cleared", "resources back",
                                   "launcher", "stopped Sample" }));
}

TEST(close_rule_1_each_step_once_when_handle_back_fails)
{
    Watch watch;
    s_script.on_back = [&]() -> bool {
        watch.host.close();
        throw std::bad_alloc();
    };
    watch.host.open(watch.app);
    trace().clear();
    press_back();
    watch.stage.run_jobs();
    EXPECT_TRUE(trace() == (Trace{ "back", "page released", "destroyed", "page gone", "area cleared",
                                   "resources back", "launcher", "stopped Sample" }));
}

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
    EXPECT_TRUE(trace() == (Trace{ "back", "page released", "destroyed", "page gone", "resources back", "launcher" }));
    s_script = Script();
    EXPECT_TRUE(watch.host.open(watch.app));
    EXPECT_EQ(times_traced("shown"), 1u);
}

/* Letting go of the page calls back into the app, for example when its text field loses the focus. */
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

TEST(close_rule_1_each_step_once_when_the_app_throws_while_the_page_is_released)
{
    Watch watch;
    s_while_releasing = [] { throw std::bad_alloc(); };
    watch.host.open(watch.app);
    trace().clear();
    watch.host.close_old_app();
    EXPECT_TRUE(trace() == CLOSED);
}

TEST(close_rule_3_left_over_request_leaves_the_next_opening_alone)
{
    Watch watch;
    const AppDescription other = app_with(create_with_every_ability, "other");
    for (const AppDescription *next : { &watch.app, &other }) {
        watch.host.open(watch.app);
        watch.host.close();
        press_back();
        watch.host.open(*next);
        trace().clear();
        watch.stage.run_jobs();
        EXPECT_TRUE(trace().empty());
        watch.host.close();
        watch.stage.run_jobs();
        EXPECT_TRUE(trace() == CLOSED);
    }
}

TEST(close_rule_3_asked_in_a_build_that_fails_leaves_the_next_app_open)
{
    Watch watch;
    s_script.on_build = [&] {
        watch.host.close_old_app();
        throw std::bad_alloc();
    };
    watch.host.open(watch.app);
    s_script = Script();
    trace().clear();
    watch.host.open(watch.app);
    EXPECT_TRUE(trace() == OPENED);
}

TEST(close_rule_4_every_call_from_another_thread_is_refused)
{
    Watch watch;
    watch.stage.is_other_thread = true;
    EXPECT_FALSE(watch.host.open(watch.app));
    EXPECT_TRUE(trace() == Trace{ "open refused: not on the UI thread" });
    watch.stage.is_other_thread = false;
    watch.host.open(watch.app);
    trace().clear();
    watch.stage.is_other_thread = true;
    watch.host.close();
    watch.host.close_old_app();
    watch.host.theme_changed();
    watch.host.screen_off();
    watch.host.screen_on();
    EXPECT_EQ(trace().size(), 5u);
    for (const std::string &line : trace()) EXPECT_TRUE(line.find("refused") != std::string::npos);
}

TEST(closer_app_closes_itself_from_its_own_button_asking_twice)
{
    Watch watch;
    watch.host.open(watch.app);
    trace().clear();
    s_closer->close();
    s_closer->close();
    EXPECT_TRUE(trace().empty());
    watch.stage.run_jobs();
    EXPECT_TRUE(trace() == CLOSED);
}

TEST(closer_app_closes_itself_from_build)
{
    Watch watch;
    s_script.on_build = [] { s_closer->close(); };
    EXPECT_TRUE(watch.host.open(watch.app));
    EXPECT_TRUE(trace() == OPENED);
    trace().clear();
    watch.stage.run_jobs();
    EXPECT_TRUE(trace() == CLOSED);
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

TEST(host_opens_the_same_app_again_at_once)
{
    Watch watch;
    watch.host.open(watch.app);
    press_back();
    trace().clear();
    EXPECT_TRUE(watch.host.open(watch.app));
    EXPECT_TRUE(trace() == OPENED);
}

TEST(host_late_news_after_closing_does_nothing)
{
    Watch watch;
    watch.host.open(watch.app);
    press_back();
    trace().clear();
    watch.host.theme_changed();
    watch.host.screen_off();
    watch.host.screen_on();
    EXPECT_TRUE(trace().empty());
}
#endif
