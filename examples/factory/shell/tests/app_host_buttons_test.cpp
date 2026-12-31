#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  app_host_buttons_test.cpp
 * @brief Which presses of the board's buttons the open app gets, and which nobody does.
 */
#include "scripted_app.h"

namespace {

void click(Watch &watch) { watch.host.note_button(AppButton::Boot, ButtonPress::Click); }

/* An app with every ability is open, and nothing is traced yet. */
struct WatchWithApp : Watch {
    WatchWithApp()
    {
        host.open(app);
        trace().clear();
    }
};

const Trace ONE_CLICK = { "Boot click" };

}   // namespace

TEST(host_passes_each_press_on_once_and_in_its_order)
{
    WatchWithApp watch;
    click(watch);
    click(watch);
    watch.host.note_button(AppButton::Power, ButtonPress::Click);
    watch.host.note_button(AppButton::Boot, ButtonPress::LongPress);
    watch.host.note_button(AppButton::Boot, ButtonPress::DoubleClick);
    EXPECT_TRUE(trace().empty());           /* it may have been another thread */
    watch.host.pass_buttons_on();
    EXPECT_TRUE(trace() == (Trace{ "Boot click", "Boot click", "Power click", "Boot long", "Boot double" }));
    watch.host.pass_buttons_on();
    EXPECT_EQ(trace().size(), size_t(5));
}

TEST(host_app_hears_nothing_from_before_it_was_open)
{
    Watch watch;
    click(watch);
    s_script.on_build = [&] {
        click(watch);
        watch.host.pass_buttons_on();
        click(watch);
    };
    watch.host.open(watch.app);
    watch.host.pass_buttons_on();
    EXPECT_TRUE(trace() == OPENED);
    trace().clear();
    click(watch);
    watch.host.pass_buttons_on();
    EXPECT_TRUE(trace() == ONE_CLICK);
}

TEST(host_app_never_hears_of_the_long_press_that_opens_the_power_menu)
{
    WatchWithApp watch;
    watch.host.note_button(AppButton::Power, ButtonPress::LongPress);
    click(watch);
    watch.host.pass_buttons_on();
    EXPECT_TRUE(trace() == ONE_CLICK);
}

/* As many as fit, so that one more finds room only if these are gone. */
TEST(host_keeps_no_press_that_nobody_wants)
{
    const auto press_many = [](Watch &watch) {
        for (uint32_t i = 0; i < ButtonQueue::CAPACITY; i++) click(watch);
        watch.host.pass_buttons_on();
    };
    Watch watch;
    const AppDescription without_buttons = app_with(create_without_abilities, "other");
    press_many(watch);
    watch.host.open(without_buttons);
    trace().clear();
    press_many(watch);
    EXPECT_TRUE(trace().empty());
    press_back();
    watch.host.open(watch.app);
    trace().clear();
    click(watch);
    watch.host.pass_buttons_on();
    EXPECT_TRUE(trace() == ONE_CLICK);
}

TEST(host_app_hears_nothing_once_it_is_to_close)
{
    WatchWithApp watch;
    click(watch);
    watch.host.close();
    click(watch);
    trace().clear();
    watch.host.pass_buttons_on();
    EXPECT_TRUE(trace().empty());
    watch.stage.run_jobs();
    EXPECT_EQ(times_traced("destroyed"), size_t(1));
    click(watch);
    watch.host.pass_buttons_on();
    EXPECT_EQ(times_traced("Boot click"), size_t(0));
}

TEST(host_app_that_closes_on_a_press_does_not_hear_the_next_one)
{
    for (const bool is_old_way : { false, true }) {
        WatchWithApp watch;
        s_script.on_button = [&] {
            if (is_old_way) watch.host.close_old_app();
            else s_closer->close();
            return true;
        };
        click(watch);
        click(watch);
        watch.host.pass_buttons_on();
        watch.stage.run_jobs();
        EXPECT_EQ(times_traced("Boot click"), size_t(1));
        EXPECT_EQ(times_traced("destroyed"), size_t(1));
    }
}

TEST(host_app_that_could_not_be_closed_goes_on_hearing_the_buttons)
{
    WatchWithApp watch;
    watch.stage.has_no_memory = true;
    watch.host.close();
    trace().clear();
    click(watch);
    watch.host.pass_buttons_on();
    EXPECT_TRUE(trace() == ONE_CLICK);
}

TEST(host_press_in_the_dark_is_not_for_the_app)
{
    WatchWithApp watch;
    watch.stage.is_display_dark = true;
    click(watch);
    watch.host.pass_buttons_on();
    EXPECT_TRUE(trace().empty());

    click(watch);                           /* and the light is there before it is passed on */
    watch.host.screen_on();
    watch.stage.is_display_dark = false;
    watch.host.pass_buttons_on();
    EXPECT_TRUE(trace() == Trace{ "screen on" });

    click(watch);
    watch.host.pass_buttons_on();
    EXPECT_EQ(times_traced("Boot click"), size_t(1));
}

TEST(host_light_makes_forget_the_press_also_for_an_app_that_does_not_listen_to_it)
{
    Watch watch;
    const AppDescription app = app_with([](const AppContext &context) {
        AppInstance instance = create_with_every_ability(context);
        instance.power = nullptr;
        return instance;
    });
    watch.host.open(app);
    trace().clear();
    click(watch);
    watch.host.screen_on();
    watch.host.pass_buttons_on();
    EXPECT_TRUE(trace().empty());
}

TEST(host_app_that_throws_on_a_press_stays_open_and_hears_the_next)
{
    WatchWithApp watch;
    s_script.on_button = []() -> bool { throw std::bad_alloc(); };
    click(watch);
    click(watch);
    watch.host.pass_buttons_on();
    EXPECT_EQ(times_traced("Boot click"), size_t(2));
    EXPECT_EQ(times_traced("destroyed"), size_t(0));
}

TEST(host_press_that_the_app_wants_is_not_for_the_shell)
{
    WatchWithApp watch;
    click(watch);
    s_script.on_button = []() -> bool { throw std::bad_alloc(); };
    click(watch);
    watch.host.pass_buttons_on();
    EXPECT_TRUE(watch.stage.left_over.empty());
}

TEST(host_press_without_an_app_is_for_the_shell_but_not_in_the_dark_or_over_a_cover)
{
    Watch watch;
    click(watch);
    watch.host.note_button(AppButton::Power, ButtonPress::LongPress);
    watch.host.pass_buttons_on();
    EXPECT_EQ(watch.stage.left_over.size(), size_t(2));
    EXPECT_TRUE(watch.stage.left_over[1] == std::make_pair(AppButton::Power, ButtonPress::LongPress));

    watch.stage.left_over.clear();
    watch.stage.is_display_dark = true;
    click(watch);
    watch.host.pass_buttons_on();
    watch.stage.is_display_dark = false;
    watch.stage.is_app_covered = true;
    click(watch);
    watch.host.pass_buttons_on();
    watch.stage.is_app_covered = false;         /* by this very press */
    click(watch);
    watch.host.pass_buttons_on();
    EXPECT_TRUE(watch.stage.left_over.empty());
}

TEST(host_press_on_the_clock_page_is_for_the_shell_and_not_for_the_app_behind_it)
{
    WatchWithApp watch;
    watch.stage.is_app_covered = watch.stage.is_clock_page_seen = true;
    click(watch);
    watch.host.pass_buttons_on();
    EXPECT_TRUE(trace().empty());
    EXPECT_EQ(watch.stage.left_over.size(), size_t(1));
}

TEST(host_press_that_the_app_does_not_want_is_for_the_shell)
{
    WatchWithApp watch;
    s_script.on_button = [] { return false; };
    click(watch);
    watch.host.pass_buttons_on();
    EXPECT_TRUE(trace() == ONE_CLICK);
    EXPECT_EQ(watch.stage.left_over.size(), size_t(1));
}

TEST(host_passes_presses_on_only_on_the_ui_thread)
{
    WatchWithApp watch;
    click(watch);
    watch.stage.is_other_thread = true;
    watch.host.pass_buttons_on();
    EXPECT_TRUE(trace() == Trace{ "pass_buttons_on refused: not on the UI thread" });
    watch.stage.is_other_thread = false;
    trace().clear();
    watch.host.pass_buttons_on();
    EXPECT_TRUE(trace() == ONE_CLICK);
}
#endif
