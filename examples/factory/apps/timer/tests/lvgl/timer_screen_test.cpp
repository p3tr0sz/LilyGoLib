#if defined(LVGL_HOST_TEST)
/**
 * @file  timer_screen_test.cpp
 * @brief The two views on real LVGL: which one is shown when, what each tap does, and when the refreshing stands.
 */
#include "open_timer.h"
#include "tools/host_test.h"
#include "ui_kit/theme.h"

using namespace timer;

typedef std::vector<std::string> Words;
typedef std::vector<Feedback> Vibrations;

static int32_t ring_value(OpenTimer &open) { return lv_arc_get_value(open.app.ring()); }
static bool is_ring_accent(OpenTimer &open)
{
    return lv_color_eq(lv_obj_get_style_arc_color(open.app.ring(), LV_PART_INDICATOR), UI_COLOR_ACCENT);
}

TEST(timer_that_is_idle_offers_the_presets_and_a_length_of_ones_own)
{
    OpenTimer open;
    EXPECT_TRUE(open.app.words() == (Words{ "1\nmin", "3\nmin", "5\nmin", "10\nmin", "15\nmin", "30\nmin", "Custom" }));
    EXPECT_TRUE(open.app.recent().empty());
    EXPECT_TRUE(open.app.felt.empty());
}

TEST(timer_starts_with_a_tap_on_each_preset)
{
    static const struct { const char *button, *time; } PRESETS[] = {
        { "1\nmin", "01:00" }, { "3\nmin", "03:00" }, { "5\nmin", "05:00" },
        { "10\nmin", "10:00" }, { "15\nmin", "15:00" }, { "30\nmin", "30:00" },
    };
    for (const auto &preset : PRESETS) {
        OpenTimer open;
        open.app.tap(open.app.button(preset.button));
        EXPECT_FALSE(open.app.shows_lengths());
        EXPECT_TRUE(open.app.shows_ring());
        EXPECT_EQ(open.app.time(), preset.time);
        EXPECT_EQ(open.app.main_symbol(), LV_SYMBOL_PAUSE);
        EXPECT_EQ(ring_value(open), 1000);
        EXPECT_TRUE(open.app.felt == Vibrations{ Feedback::Start });
        EXPECT_TRUE(open.countdown.remembered.empty());
    }
}

TEST(timer_shows_what_is_left_rounded_up)
{
    OpenTimer open;
    open.countdown.start(3600);
    open.app.power->screen_on();
    open.app.tap(open.app.row(0));
    static const struct { uint32_t left_ms; const char *time; int32_t ring; } CASES[] = {
        { 3600000, "1:00:00", 1000 }, { 3599000, "59:59", 999 }, { 60000, "01:00", 16 }, { 59001, "01:00", 16 },
        { 59000, "00:59", 16 }, { 1, "00:01", 0 }, { 0, "00:00", 0 },
    };
    for (const auto &one : CASES) {
        open.countdown.left = one.left_ms;
        open.app.run(250);
        EXPECT_EQ(open.app.time(), one.time);
        EXPECT_EQ(ring_value(open), one.ring);
    }
}

TEST(timer_ring_empties_clockwise_from_the_top)
{
    OpenTimer open;
    open.app.tap(open.app.button("1\nmin"));
    open.countdown.left = 15000;
    open.app.run(250);
    EXPECT_EQ(lv_arc_get_rotation(open.app.ring()), 270);
    EXPECT_EQ(static_cast<int>(lv_arc_get_angle_start(open.app.ring())), 270);      /* the last quarter before the top */
    EXPECT_EQ(static_cast<int>(lv_arc_get_angle_end(open.app.ring())), 360);
}

TEST(timer_ring_does_not_follow_a_finger)
{
    OpenTimer open;
    open.app.tap(open.app.button("1\nmin"));
    open.countdown.left = 30000;
    open.app.tap(open.app.main_button());
    lv_area_t area;
    lv_obj_get_coords(open.app.ring(), &area);
    ScriptedScreen &screen = ScriptedScreen::get();
    screen.press(screen.finger, (area.x1 + area.x2) / 2, area.y1 + 6);
    screen.slide(screen.finger, 80, 40, 200);
    EXPECT_EQ(ring_value(open), 500);
    screen.lift(screen.finger);
    EXPECT_EQ(ring_value(open), 500);
}

TEST(timer_pauses_and_goes_on_with_the_same_button)
{
    OpenTimer open;
    open.app.tap(open.app.button("1\nmin"));
    open.countdown.left = 30500;
    open.app.tap(open.app.main_button());
    EXPECT_TRUE(open.countdown.state() == CountdownState::Paused);
    EXPECT_EQ(open.app.time(), "00:31");
    EXPECT_EQ(open.app.main_symbol(), LV_SYMBOL_PLAY);
    open.app.tap(open.app.main_button());
    EXPECT_TRUE(open.countdown.state() == CountdownState::Running);
    EXPECT_EQ(open.app.main_symbol(), LV_SYMBOL_PAUSE);
    EXPECT_TRUE(open.app.felt == (Vibrations{ Feedback::Start, Feedback::Stop, Feedback::Start }));
}

TEST(timer_is_cancelled_without_a_question_while_it_runs_and_while_it_is_paused)
{
    for (const bool is_paused : { false, true }) {
        OpenTimer open;
        open.app.tap(open.app.button("5\nmin"));
        if (is_paused) open.app.tap(open.app.main_button());
        open.app.felt.clear();
        open.app.tap(open.app.cancel_button());
        EXPECT_TRUE(open.countdown.state() == CountdownState::Idle);
        EXPECT_TRUE(open.app.shows_lengths());
        EXPECT_FALSE(open.app.shows_ring());
        EXPECT_TRUE(open.app.felt == Vibrations{ Feedback::Stop });
    }
}

TEST(timer_that_ends_goes_back_to_the_top_of_the_lengths)
{
    OpenTimer open;
    open.app.tap(open.app.button("1\nmin"));
    lv_obj_scroll_to_y(open.app.page(), 60, LV_ANIM_OFF);
    open.end();
    EXPECT_TRUE(open.app.shows_lengths());
    EXPECT_FALSE(open.app.shows_ring());
    EXPECT_EQ(lv_obj_get_scroll_y(open.app.page()), 0);
    EXPECT_TRUE(open.app.felt == Vibrations{ Feedback::Start });
}

/* The recent lengths and "Custom" are only in reach on a page that is scrolled. */
TEST(timer_started_from_the_end_of_the_page_shows_all_of_the_ring)
{
    OpenWithRecent<5400, 302, 3910> open;
    lv_obj_scroll_to_y(open.app.page(), LV_COORD_MAX, LV_ANIM_OFF);
    EXPECT_TRUE(lv_obj_get_scroll_y(open.app.page()) > 0);
    open.app.tap(open.app.button("5 min\n2 s"));
    EXPECT_TRUE(open.app.shows_ring());
    EXPECT_EQ(lv_obj_get_scroll_y(open.app.page()), 0);
    lv_area_t page, ring;
    lv_obj_get_coords(open.app.page(), &page);
    lv_obj_get_coords(open.app.ring(), &ring);
    EXPECT_TRUE(ring.y1 >= page.y1);
}

TEST(timer_that_waits_behind_another_ring_stays_at_zero_until_it_rings)
{
    OpenTimer open;
    open.app.tap(open.app.button("1\nmin"));
    open.countdown.left = 0;
    open.app.run(1000);
    EXPECT_TRUE(open.app.shows_ring());
    EXPECT_EQ(open.app.time(), "00:00");
    open.end();
    EXPECT_TRUE(open.app.shows_lengths());
}

/* The ring page lies over it at that moment, but a finger may be faster. */
TEST(timer_whose_pause_button_is_tapped_when_it_has_just_ended_stays_idle)
{
    OpenTimer open;
    open.app.tap(open.app.button("1\nmin"));
    open.countdown.now = CountdownState::Idle;
    lv_obj_send_event(open.app.main_button(), LV_EVENT_CLICKED, nullptr);
    EXPECT_TRUE(open.countdown.state() == CountdownState::Idle);
    EXPECT_TRUE(open.app.shows_lengths());
    EXPECT_TRUE(open.app.felt == (Vibrations{ Feedback::Start, Feedback::Stop }));
}

TEST(timer_is_read_only_while_it_runs)
{
    OpenTimer open;
    const auto times_read_in_a_second = [&] {
        open.countdown.times_read = 0;
        open.app.run(1000);
        return open.countdown.times_read;
    };
    EXPECT_EQ(times_read_in_a_second(), 0);
    open.app.tap(open.app.button("1\nmin"));
    EXPECT_TRUE(times_read_in_a_second() >= 4);
    open.app.tap(open.app.main_button());
    EXPECT_EQ(times_read_in_a_second(), 0);
    open.app.tap(open.app.main_button());
    EXPECT_TRUE(times_read_in_a_second() >= 4);
    open.app.tap(open.app.cancel_button());
    EXPECT_EQ(times_read_in_a_second(), 0);
}

TEST(timer_is_not_drawn_in_the_dark_and_is_right_at_once_with_the_light)
{
    OpenTimer open;
    open.app.tap(open.app.button("3\nmin"));
    open.app.power->screen_off();
    open.countdown.left = 61000;
    open.countdown.times_read = 0;
    open.app.run(1000);
    EXPECT_EQ(open.countdown.times_read, 0);
    EXPECT_EQ(open.app.time(), "03:00");
    open.app.power->screen_on();
    EXPECT_EQ(open.app.time(), "01:01");
    open.countdown.left = 60000;
    open.app.run(250);
    EXPECT_EQ(open.app.time(), "01:00");
}

TEST(timer_that_ended_in_the_dark_shows_the_lengths_with_the_light)
{
    OpenTimer open;
    open.app.tap(open.app.button("3\nmin"));
    open.app.power->screen_off();
    open.end();
    EXPECT_TRUE(open.app.shows_ring());
    open.app.power->screen_on();
    EXPECT_TRUE(open.app.shows_lengths());
    EXPECT_FALSE(open.app.shows_ring());
}

TEST(timer_that_is_paused_or_idle_stays_unread_after_the_dark)
{
    for (const bool is_paused : { false, true }) {
        OpenTimer open;
        if (is_paused) {
            open.app.tap(open.app.button("3\nmin"));
            open.app.tap(open.app.main_button());
        }
        open.app.power->screen_off();
        open.app.power->screen_on();
        open.countdown.times_read = 0;
        open.app.run(1000);
        EXPECT_EQ(open.countdown.times_read, 0);
    }
}

TEST(timer_lengths_stay_scrolled_through_the_dark)
{
    OpenWithRecent<5400, 302, 3910> open;
    lv_obj_scroll_to_y(open.app.page(), LV_COORD_MAX, LV_ANIM_OFF);
    const int32_t left_at = lv_obj_get_scroll_y(open.app.page());
    EXPECT_TRUE(left_at > 0);
    open.app.power->screen_off();
    open.app.power->screen_on();
    EXPECT_EQ(lv_obj_get_scroll_y(open.app.page()), left_at);
}

static int s_drawn;
static void count_drawn(lv_event_t *) { s_drawn++; }

/* LVGL draws a label again when it is given the text that it has. */
TEST(timer_draws_nothing_while_its_second_and_its_ring_stay_the_same)
{
    OpenTimer open;
    open.countdown.start(3600);
    open.app.power->screen_on();
    open.app.tap(open.app.row(0));
    open.app.run(500);
    s_drawn = 0;
    lv_display_add_event_cb(lv_display_get_default(), count_drawn, LV_EVENT_INVALIDATE_AREA, nullptr);
    open.app.run(1000);
    EXPECT_EQ(s_drawn, 0);
    open.countdown.left -= 1000;
    open.app.run(250);
    EXPECT_TRUE(s_drawn > 0);
    lv_display_remove_event_cb_with_user_data(lv_display_get_default(), count_drawn, nullptr);
}

TEST(timer_ring_follows_the_theme)
{
    OpenTimer open;
    EXPECT_TRUE(is_ring_accent(open));
    const ThemeColors before = { ui_active_accent, ui_active_accent_dim, ui_active_card_bg, ui_active_track };
    ui_set_theme_colors({ 0x123456, 0x102030, 0x654321, 0x111111 });
    EXPECT_FALSE(is_ring_accent(open));
    open.app.theme->theme_changed();
    EXPECT_TRUE(is_ring_accent(open));
    EXPECT_TRUE(lv_color_eq(lv_obj_get_style_arc_color(open.app.ring(), LV_PART_MAIN), UI_COLOR_CARD_BG));
    ui_set_theme_colors(before);
}
#endif /* LVGL_HOST_TEST */
