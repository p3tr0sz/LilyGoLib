#if defined(LVGL_HOST_TEST)
/**
 * @file  watch_stage_test.cpp
 * @brief With LVGL's own tiles, groups and timers: what the watch does around an app that opens, closes, is refused or
 *        stops, and in which order.
 */
#include "staged_watch.h"

#include "core/lifecycle/ram_watch.h"
#include "core/memory/app_ram_observer.h"

#include <new>

namespace {

const Asked OPENED = { "part taken", "tap felt", "note sample", "accent of Tools", "build", "wipe from the right" };
const Asked CLOSED = { "end", "part back", "note none", "launcher returns", "wipe from the left", "tap felt" };

void expect_launcher(const StagedWatch &watch)
{
    EXPECT_FALSE(watch.is_app_in_front());
    EXPECT_TRUE(watch.has_keys(watch.launcher_keys));
    EXPECT_TRUE(watch.do_timers_run());
    EXPECT_EQ(lv_obj_get_child_count(watch.app_tile), 0u);
    EXPECT_TRUE(open_app_lease_held() == nullptr);
    EXPECT_STREQ(open_app_lease_app(), "");
}

void expect_app(const StagedWatch &watch)
{
    EXPECT_TRUE(watch.is_app_in_front());
    EXPECT_TRUE(watch.has_keys(watch.app_keys));
    EXPECT_TRUE(watch.do_timers_rest());
    EXPECT_EQ(lv_obj_get_child_count(watch.app_tile), 1u);
}

struct NotedMeasuring final : AppRamObserver {
    NotedMeasuring() { ram_watch_set_observer(this); }
    ~NotedMeasuring() { ram_watch_set_observer(nullptr); }
    void app_opened(const char *, internal_ram_t) override {}
    void app_refused() override {}
    void app_closed() override { ask("memory measured"); }
};

}   // namespace

TEST(stage_brings_the_app_in_from_the_right_once_it_is_built)
{
    StagedWatch watch;
    s_sample.on_build = [&watch](lv_obj_t *) {
        EXPECT_FALSE(watch.is_app_in_front());
        EXPECT_TRUE(watch.has_keys(watch.app_keys));        /* what it builds goes into its own group */
        EXPECT_STREQ(open_app_lease_app(), "Sample");
    };
    EXPECT_TRUE(watch.host.open(watch.app));
    EXPECT_EQ(s_asked, OPENED);
    expect_app(watch);
}

TEST(stage_brings_the_launcher_back_from_the_left_with_its_keys_and_timers)
{
    StagedWatch watch;
    watch.host.open(watch.app);
    watch.screen.run(5000);
    watch.start_anew();
    EXPECT_TRUE(lv_display_get_inactive_time(nullptr) >= 5000);
    watch.host.close_old_app();
    EXPECT_EQ(s_asked, CLOSED);
    expect_launcher(watch);
    EXPECT_EQ(lv_display_get_inactive_time(nullptr), 0u);   /* or it went dark right after a long look at an app */
    EXPECT_TRUE(lv_group_get_focused(watch.launcher_keys) == watch.icon);
}

TEST(stage_measures_the_memory_of_a_closed_app_once_its_parts_are_back)
{
    StagedWatch watch;
    watch.host.open(watch.app);
    watch.start_anew();
    const NotedMeasuring measuring;
    watch.host.close_old_app();
    Asked expected = CLOSED;
    expected.insert(expected.begin() + 2, "memory measured");       /* right after "part back" */
    EXPECT_EQ(s_asked, expected);
    EXPECT_EQ(log_of_test().find("close 'Sample': "), 0u);
}

TEST(stage_in_the_dark_changes_the_tile_without_a_wipe)
{
    StagedWatch watch;
    s_is_stage_dark = true;
    watch.host.open(watch.app);
    expect_app(watch);
    watch.host.close_old_app();
    expect_launcher(watch);
    for (const std::string &asked : s_asked) EXPECT_TRUE(asked.find("wipe") == std::string::npos);
}

TEST(stage_of_a_locked_watch_opens_nothing)
{
    StagedWatch watch;
    lv_obj_add_flag(watch.tiles, LV_OBJ_FLAG_HIDDEN);
    EXPECT_FALSE(watch.host.open(watch.app));
    EXPECT_EQ(s_asked, Asked{});
    EXPECT_EQ(log_of_test(), "");
    expect_launcher(watch);
    lv_obj_remove_flag(watch.tiles, LV_OBJ_FLAG_HIDDEN);
    EXPECT_TRUE(watch.host.open(watch.app));
}

TEST(stage_before_the_launcher_stands_opens_nothing)
{
    StagedWatch watch;
    WatchStage early{ NOTED_PARTS };
    AppHost host{ early, watch.heap, NO_APPS };
    EXPECT_FALSE(host.open(watch.app));
    host.close();
    host.theme_changed();
    EXPECT_EQ(s_asked, Asked{});
    early.start(watch.launcher_screen());
    EXPECT_TRUE(host.open(watch.app));
    host.close_old_app();
}

TEST(stage_says_why_a_part_was_refused_and_the_launcher_stays_as_it_is)
{
    StagedWatch watch;
    s_is_part_busy = true;
    EXPECT_FALSE(watch.host.open(watch.app));
    EXPECT_EQ(s_asked, Asked{ "refused Sample: It is busy." });
    EXPECT_TRUE(log_of_test().find("refused 'Sample': It is busy.") != std::string::npos);
    expect_launcher(watch);
}

TEST(stage_says_that_memory_was_refused_and_gives_the_parts_back)
{
    StagedWatch watch;
    AppDescription app = watch.app;
    app.min_free_internal = 200 * 1024;
    EXPECT_FALSE(watch.host.open(app));
    EXPECT_EQ(s_asked.size(), 4u);
    EXPECT_EQ(s_asked.front(), "part taken");
    EXPECT_EQ(s_asked.at(1).find("refused Sample: "), 0u);
    EXPECT_EQ(s_asked.at(2), "part back");
    EXPECT_TRUE(log_of_test().find("close 'Sample'") == std::string::npos);     /* it counts as refused, not as closed */
    expect_launcher(watch);
}

TEST(stage_of_an_app_that_throws_while_it_opens_is_empty_before_the_person_is_told)
{
    StagedWatch watch;
    watch.host.open(watch.app);             /* LVGL has no current tile before the first one is chosen, and would wipe */
    watch.host.close_old_app();
    watch.start_anew();
    s_sample.on_build = [&watch](lv_obj_t *) {
        lv_obj_create(watch.app_tile);                      /* beside its page, as an old app does */
        throw std::bad_alloc();
    };
    EXPECT_TRUE(watch.host.open(watch.app));
    EXPECT_EQ(s_asked, (Asked{ "part taken", "tap felt", "note sample", "accent of Tools", "build", "end", "note none", "accent off",
                               "part back", "note none", "launcher returns", "tap felt", "stopped Sample" }));
    expect_launcher(watch);
}

TEST(stage_shows_no_other_app_while_the_open_one_is_about_to_close)
{
    StagedWatch watch;
    const AppDescription other = staged_app("other", "Other");
    watch.host.open(watch.app);
    s_sample_closer->close();
    watch.start_anew();
    EXPECT_FALSE(watch.host.open(other));
    EXPECT_EQ(s_asked, Asked{});
    expect_app(watch);
    watch.screen.run(20);
    EXPECT_EQ(s_asked, CLOSED);
    expect_launcher(watch);

    watch.start_anew();
    EXPECT_TRUE(watch.host.open(other));
    watch.screen.run(100);                                  /* no request to close is left from the one before */
    EXPECT_TRUE(watch.host.current_app() == &other);
    EXPECT_EQ(s_asked.at(2), "note other");
    expect_app(watch);
}

TEST(stage_refuses_another_app_from_the_end_of_the_open_one)
{
    StagedWatch watch;
    const AppDescription other = staged_app("other", "Other");
    bool is_opened = true;
    s_sample.on_end = [&] { is_opened = watch.host.open(other); };
    watch.host.open(watch.app);
    watch.start_anew();
    watch.host.close_old_app();
    EXPECT_FALSE(is_opened);
    EXPECT_EQ(s_asked, CLOSED);
    expect_launcher(watch);
}

TEST(stage_leaves_the_app_open_when_there_is_no_memory_to_run_something_soon)
{
    StagedWatch watch;
    watch.host.open(watch.app);
    watch.start_anew();
    {
        const LvglShortage shortage;
        watch.host.close();
    }
    EXPECT_EQ(log_of_test(), "app host: close refused, no memory for it\n");
    watch.screen.run(20);
    expect_app(watch);
    watch.host.close();
    watch.screen.run(20);
    expect_launcher(watch);
}

TEST(stage_of_another_thread_refuses_and_says_so_in_the_log)
{
    StagedWatch watch;
    s_is_stage_on_ui_thread = false;
    EXPECT_FALSE(watch.host.open(watch.app));
    EXPECT_EQ(s_asked, Asked{});
    EXPECT_EQ(log_of_test(), "app host: open refused, not on the UI thread\n");
    s_is_stage_on_ui_thread = true;
}

TEST(stage_logs_a_slow_closing_with_the_name_and_both_times)
{
    StagedWatch watch;
    watch.stage.log_slow_closing(watch.app, 700, 650);
    EXPECT_EQ(log_of_test(), "slow closing: 'Sample' took 700 ms, 650 of them its own\n");
}

/* The app stays open under the clock, on every board that locks its screen. */
TEST(stage_says_that_the_buttons_are_taken_under_the_clock_and_under_a_cover)
{
    StagedWatch watch;
    watch.host.open(watch.app);
    EXPECT_FALSE(watch.stage.are_buttons_taken());
    lv_obj_add_flag(watch.tiles, LV_OBJ_FLAG_HIDDEN);
    EXPECT_TRUE(watch.stage.are_buttons_taken());
    lv_obj_remove_flag(watch.tiles, LV_OBJ_FLAG_HIDDEN);
    EXPECT_FALSE(watch.stage.are_buttons_taken());
    s_is_button_awaited = true;
    EXPECT_TRUE(watch.stage.are_buttons_taken());
    s_is_button_awaited = false;
    lv_obj_t *const cover = lv_obj_create(lv_layer_top());
    lv_obj_set_size(cover, LV_PCT(100), LV_PCT(100));
    EXPECT_TRUE(watch.stage.are_buttons_taken());
    lv_obj_delete(cover);
    EXPECT_FALSE(watch.stage.are_buttons_taken());
}

TEST(stage_gives_a_press_that_no_app_wants_to_the_board_also_on_the_clock_page)
{
    StagedWatch watch;
    const auto click = [&] {
        watch.start_anew();
        watch.host.note_button(AppButton::Boot, ButtonPress::Click);
        watch.host.pass_buttons_on();
        return s_asked == Asked{ "Boot left over" };
    };
    EXPECT_TRUE(click());
    lv_obj_add_flag(watch.tiles, LV_OBJ_FLAG_HIDDEN);
    EXPECT_TRUE(watch.stage.is_locked());
    EXPECT_TRUE(click());
    lv_obj_t *const cover = lv_obj_create(lv_layer_top());
    lv_obj_set_size(cover, LV_PCT(100), LV_PCT(100));
    EXPECT_FALSE(watch.stage.is_locked());
    EXPECT_FALSE(click());
    lv_obj_delete(cover);
    s_is_button_awaited = true;
    EXPECT_FALSE(click());
    s_is_button_awaited = false;
    lv_obj_remove_flag(watch.tiles, LV_OBJ_FLAG_HIDDEN);
    EXPECT_FALSE(watch.stage.is_locked());
}

TEST(stage_of_a_board_whose_timers_go_on_over_an_app)
{
    StagedWatch watch;
    watch.stage.start({ watch.tiles, watch.launcher_keys, watch.app_keys, {} });
    watch.host.open(watch.app);
    EXPECT_TRUE(watch.is_app_in_front());
    EXPECT_TRUE(watch.do_timers_run());
    watch.host.close_old_app();
    expect_launcher(watch);
}
#endif /* LVGL_HOST_TEST */
