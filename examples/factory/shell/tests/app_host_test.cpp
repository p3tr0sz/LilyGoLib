#if defined(LIFECYCLE_HOST_TEST)
#include "shell/app_host.h"

#include "core/app/tests/app_fixture.h"
#include "fake_stage.h"
#include "tools/host_test.h"

#include <functional>
#include <new>

namespace {

/* What the next app does; tests set it before opening. */
struct Script {
    std::function<void()> on_build = [] {};
    std::function<bool()> on_back = [] { return false; };
    std::function<void()> on_news = [] {};
    std::function<void()> on_destroy = [] {};
};
Script s_script;

class ScriptedApp final : public AppScreen, public BackHandler, public ThemeListener, public PowerListener {
public:
    ~ScriptedApp() override
    {
        trace().push_back("destroyed");
        s_script.on_destroy();
    }
    void build(lv_obj_t *) override
    {
        trace().push_back("build");
        s_script.on_build();
    }
    bool handle_back() override
    {
        trace().push_back("back");
        return s_script.on_back();
    }
    void theme_changed() override { news("theme"); }
    void screen_off() override { news("screen off"); }
    void screen_on() override { news("screen on"); }

private:
    static void news(const char *what)
    {
        trace().push_back(what);
        s_script.on_news();
    }
};

AppInstance create_with_every_ability(const AppContext &)
{
    auto app = std::make_unique<ScriptedApp>();
    AppInstance instance;
    instance.back = app.get();
    instance.theme = app.get();
    instance.power = app.get();
    instance.screen = std::move(app);
    return instance;
}

AppInstance create_without_abilities(const AppContext &)
{
    AppInstance instance;
    instance.screen = std::make_unique<ScriptedApp>();
    return instance;
}

AppInstance create_that_throws(const AppContext &)
{
    throw std::bad_alloc();
}

AppDescription app_with(AppInstance (*create)(const AppContext &), const char *id = "sample")
{
    AppDescription app = fixture_app(id, "Sample");
    app.create = create;
    return app;
}

const Trace OPENED = { "resources for sample", "before sample", "page Sample", "build", "shown" };
const Trace CLOSED = { "destroyed", "page gone", "resources back", "launcher" };

struct Watch {
    Watch() { s_script = Script(); }
    ~Watch() { s_script = Script(); }

    FakeStage stage;
    AppHost host{ stage };
    const AppDescription app = app_with(create_with_every_ability);
};

}   // namespace

TEST(host_opens_an_app_on_a_titled_page)
{
    Watch watch;
    EXPECT_TRUE(watch.host.open(watch.app));
    EXPECT_TRUE(trace() == OPENED);
}

TEST(host_whole_screen_app_gets_no_page)
{
    Watch watch;
    AppDescription app = watch.app;
    app.frame = AppFrame::WholeScreen;
    EXPECT_TRUE(watch.host.open(app));
    watch.host.close();
    EXPECT_EQ(times_traced("page Sample"), 0u);
    EXPECT_EQ(times_traced("page gone"), 0u);
    EXPECT_EQ(times_traced("destroyed"), 1u);
}

TEST(host_back_closes_app_then_page_then_resources_then_launcher)
{
    Watch watch;
    s_script.on_back = [] { return false; };
    watch.host.open(watch.app);
    trace().clear();
    press_back();
    EXPECT_TRUE(trace() == (Trace{ "back", "destroyed", "page gone", "resources back", "launcher" }));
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
    EXPECT_TRUE(trace() == (Trace{ "resources for sample", "before sample", "page Sample", "page gone",
                                   "area cleared", "resources back", "launcher", "stopped Sample" }));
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
    watch.host.close();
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

TEST(host_opens_the_same_app_again_at_once)
{
    Watch watch;
    watch.host.open(watch.app);
    press_back();
    trace().clear();
    EXPECT_TRUE(watch.host.open(watch.app));
    EXPECT_TRUE(trace() == OPENED);
    trace().clear();
    watch.host.close();
    EXPECT_TRUE(trace() == CLOSED);
}

TEST(host_closed_twice_destroys_once)
{
    Watch watch;
    watch.host.open(watch.app);
    watch.host.close();
    watch.host.close();
    EXPECT_EQ(times_traced("destroyed"), 1u);
    EXPECT_EQ(times_traced("page gone"), 1u);
    EXPECT_EQ(times_traced("launcher"), 2u);
}

TEST(host_late_callbacks_after_closing_do_nothing)
{
    Watch watch;
    watch.host.open(watch.app);
    watch.host.close();
    trace().clear();
    press_back();
    watch.host.theme_changed();
    watch.host.screen_off();
    watch.host.screen_on();
    EXPECT_TRUE(trace().empty());
}

TEST(host_close_from_inside_the_app_waits_until_the_app_returned)
{
    Watch watch;
    const auto close = [&] {
        watch.host.close();
        EXPECT_EQ(times_traced("destroyed"), 0u);
    };
    s_script.on_build = close;
    EXPECT_TRUE(watch.host.open(watch.app));
    EXPECT_EQ(times_traced("shown"), 0u);
    EXPECT_EQ(times_traced("destroyed"), 1u);

    trace().clear();
    s_script = Script();
    s_script.on_back = [&] { close(); return true; };
    watch.host.open(watch.app);
    press_back();
    EXPECT_EQ(times_traced("destroyed"), 1u);

    trace().clear();
    s_script = Script();
    s_script.on_news = close;
    watch.host.open(watch.app);
    watch.host.screen_off();
    EXPECT_EQ(times_traced("destroyed"), 1u);
}

TEST(host_app_that_closes_while_destroyed_is_closed_once)
{
    Watch watch;
    s_script.on_destroy = [&] { watch.host.close(); };
    watch.host.open(watch.app);
    trace().clear();
    press_back();
    EXPECT_TRUE(trace() == (Trace{ "back", "destroyed", "page gone", "resources back", "launcher" }));
    s_script = Script();
    EXPECT_TRUE(watch.host.open(watch.app));
    EXPECT_EQ(times_traced("shown"), 1u);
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
#endif
