#if defined(LIFECYCLE_HOST_TEST)
#include "scripted_app.h"
#include "tools/host_test.h"

#include <type_traits>

TEST(host_opens_an_app_on_a_titled_page)
{
    Watch watch;
    EXPECT_TRUE(watch.host.open(watch.app));
    EXPECT_TRUE(trace() == OPENED);
}

static AppDescription framed(AppDescription app, AppFrame frame)
{
    app.frame = frame;
    return app;
}

TEST(host_whole_screen_app_gets_a_bare_page_and_closes_like_any_other)
{
    Watch watch;
    const AppDescription app = framed(watch.app, AppFrame::WholeScreen);
    EXPECT_TRUE(watch.host.open(app));
    EXPECT_TRUE(trace() == (Trace{ "resources for sample", "took reserve", "before sample", "bare page", "build", "shown" }));
    trace().clear();
    watch.host.close();
    watch.stage.run_jobs();
    EXPECT_TRUE(trace() == CLOSED);
}

TEST(host_back_on_a_whole_screen_app_asks_the_app_first)
{
    Watch watch;
    const AppDescription app = framed(watch.app, AppFrame::WholeScreen);
    bool in_a_mode = true;
    s_script.on_back = [&] { return std::exchange(in_a_mode, false); };
    watch.host.open(app);
    trace().clear();
    press_back();
    EXPECT_TRUE(trace() == Trace{ "back" });
    trace().clear();
    press_back();
    EXPECT_EQ(trace().front(), "back");
    trace().erase(trace().begin());
    EXPECT_TRUE(trace() == CLOSED);
}

TEST(host_back_closes_a_whole_screen_app_without_a_handler)
{
    Watch watch;
    const AppDescription app = framed(app_with(create_without_abilities), AppFrame::WholeScreen);
    watch.host.open(app);
    trace().clear();
    press_back();
    EXPECT_TRUE(trace() == CLOSED);
}

TEST(host_old_app_gets_no_page_also_after_an_app_that_had_one)
{
    Watch watch;
    watch.host.open(watch.app);
    press_back();
    const AppDescription old = framed(watch.app, AppFrame::OldApp);
    trace().clear();
    watch.host.open(old);
    watch.host.close_old_app();
    EXPECT_TRUE(trace() == (Trace{ "resources for sample", "took reserve", "before sample", "build", "shown",
                                   "freed reserve", "destroyed", "resources back", "launcher" }));
}

TEST(host_back_while_the_app_is_being_built_does_nothing)
{
    Watch watch;
    s_script.on_build = [] { press_back(); };
    EXPECT_TRUE(watch.host.open(watch.app));
    EXPECT_TRUE(trace() == OPENED);
}

/* Apps from before the contract title their page with it, so it has to be known while they are built. */
TEST(host_knows_the_current_app_from_before_it_is_built_until_it_is_destroyed)
{
    Watch watch;
    const AppDescription *in_build = nullptr;
    const AppDescription *in_destructor = &watch.app;
    s_script.on_build = [&] { in_build = watch.host.current_app(); };
    s_script.on_destroy = [&] { in_destructor = watch.host.current_app(); };
    EXPECT_TRUE(watch.host.current_app() == nullptr);
    watch.host.open(watch.app);
    EXPECT_TRUE(in_build == &watch.app);
    EXPECT_TRUE(watch.host.current_app() == &watch.app);
    press_back();
    EXPECT_TRUE(in_destructor == nullptr);
    EXPECT_TRUE(watch.host.current_app() == nullptr);
}

TEST(host_back_handled_inside_keeps_the_app_open)
{
    Watch watch;
    bool in_a_mode = true;
    s_script.on_back = [&] { return std::exchange(in_a_mode, false); };
    watch.host.open(watch.app);
    trace().clear();
    press_back();
    EXPECT_TRUE(trace() == Trace{ "back" });
    press_back();
    EXPECT_EQ(times_traced("destroyed"), 1u);
}

TEST(host_app_without_abilities_opens_hears_nothing_and_closes)
{
    Watch watch;
    const AppDescription app = app_with(create_without_abilities);
    watch.host.open(app);
    trace().clear();
    watch.host.theme_changed();
    watch.host.screen_off();
    watch.host.screen_on();
    EXPECT_TRUE(trace().empty());
    press_back();
    EXPECT_TRUE(trace() == CLOSED);
}

TEST(host_passes_theme_and_screen_news_to_the_open_app)
{
    Watch watch;
    watch.host.open(watch.app);
    trace().clear();
    watch.host.theme_changed();
    watch.host.screen_off();
    watch.host.screen_on();
    EXPECT_TRUE(trace() == (Trace{ "theme", "screen off", "screen on" }));
}

TEST(host_create_without_a_screen_goes_back_to_the_launcher)
{
    Watch watch;
    const AppDescription app = app_with(fixture_create);
    EXPECT_TRUE(watch.host.open(app));
    EXPECT_TRUE(trace() == (Trace{ "resources for sample", "took reserve", "before sample", "page Sample",
                                   "freed reserve", "page released", "page gone", "area cleared", "resources back", "launcher", "stopped Sample" }));
    EXPECT_TRUE(watch.host.open(watch.app));
}

TEST(host_app_that_throws_while_opening_is_closed_and_named)
{
    Watch watch;
    const AppDescription app = app_with(create_that_throws);
    EXPECT_TRUE(watch.host.open(app));
    EXPECT_EQ(times_traced("shown"), 0u);
    EXPECT_EQ(times_traced("stopped Sample"), 1u);
    trace().clear();
    s_script.on_build = [] { throw std::bad_alloc(); };
    EXPECT_TRUE(watch.host.open(watch.app));
    EXPECT_EQ(times_traced("destroyed"), 1u);
    EXPECT_EQ(times_traced("resources back"), 1u);
    EXPECT_EQ(times_traced("stopped Sample"), 1u);
}

TEST(host_app_that_throws_on_back_is_closed_once)
{
    Watch watch;
    s_script.on_back = []() -> bool { throw std::bad_alloc(); };
    watch.host.open(watch.app);
    press_back();
    EXPECT_EQ(times_traced("destroyed"), 1u);
    EXPECT_EQ(times_traced("page gone"), 1u);
    EXPECT_EQ(times_traced("resources back"), 1u);
    EXPECT_EQ(times_traced("stopped Sample"), 1u);
}

TEST(host_app_that_throws_on_news_stays_open)
{
    Watch watch;
    s_script.on_news = [] { throw std::bad_alloc(); };
    watch.host.open(watch.app);
    watch.host.theme_changed();
    EXPECT_EQ(times_traced("destroyed"), 0u);
    watch.host.close_old_app();
    EXPECT_EQ(times_traced("destroyed"), 1u);
}

TEST(host_refused_resources_change_nothing)
{
    Watch watch;
    watch.stage.refuses = true;
    EXPECT_FALSE(watch.host.open(watch.app));
    EXPECT_TRUE(trace() == Trace{ "refused sample" });
    watch.stage.refuses = false;
    EXPECT_TRUE(watch.host.open(watch.app));
}

TEST(host_locked_screen_opens_nothing)
{
    Watch watch;
    watch.stage.is_locked = true;
    EXPECT_FALSE(watch.host.open(watch.app));
    EXPECT_TRUE(trace().empty());
}

TEST(host_refuses_to_open_while_another_app_is_open)
{
    Watch watch;
    const AppDescription other = app_with(create_with_every_ability, "other");
    watch.host.open(watch.app);
    trace().clear();
    EXPECT_FALSE(watch.host.open(other));
    EXPECT_FALSE(watch.host.open(watch.app));
    EXPECT_TRUE(trace().empty());
    press_back();
    EXPECT_EQ(times_traced("destroyed"), 1u);
}

TEST(host_app_cannot_open_another_from_inside)
{
    Watch watch;
    bool opened = true;
    s_script.on_build = [&] { opened = watch.host.open(watch.app); };
    watch.host.open(watch.app);
    EXPECT_FALSE(opened);
    EXPECT_EQ(times_traced("build"), 1u);
}

TEST(host_app_cannot_open_another_from_its_destructor)
{
    Watch watch;
    bool opened = true;
    s_script.on_destroy = [&] {
        s_script.on_destroy = [] {};
        opened = watch.host.open(watch.app);
    };
    watch.host.open(watch.app);
    trace().clear();
    press_back();
    EXPECT_FALSE(opened);
    EXPECT_EQ(times_traced("destroyed"), 1u);
    EXPECT_TRUE(watch.host.open(watch.app));
}

TEST(host_logs_an_app_that_waits_for_buttons_it_will_not_hear_of)
{
    Watch watch;
    const AppDescription app = app_with(create_with_buttons, "with-buttons");
    EXPECT_TRUE(watch.host.open(app));
    EXPECT_EQ(times_traced("handle_button refused: not passed on to 'Sample' yet"), 1u);
    EXPECT_EQ(times_traced("shown"), 1u);
}

/* What the contract promises to whoever destroys an app, and why nothing there needs to be caught. */
static_assert(std::is_nothrow_destructible<AppScreen>::value, "the destructor of an app does not throw");
#endif
