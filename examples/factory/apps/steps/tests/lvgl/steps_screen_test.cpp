#if defined(LVGL_HOST_TEST)
/**
 * @file  steps_screen_test.cpp
 * @brief The page on real LVGL: the numbers and bars of the days, how soon they change, and the switch.
 */
#include "open_steps.h"
#include "tools/host_test.h"
#include "ui_kit/tests/lvgl/board_of_test.h"
#include "ui_kit/theme.h"

using namespace steps;

typedef std::vector<std::string> Rows;
typedef std::vector<int32_t> Fills;

static FakeCounter counter_with(const std::vector<std::optional<uint32_t>> &counts)
{
    FakeCounter counter;
    counter.has(counts);
    return counter;
}

static const std::vector<std::optional<uint32_t>> A_FULL_WEEK = { 4000, 12000, 6000, 0, 3000, 9000, 5250 };

TEST(steps_page_shows_today_and_seven_days_on_one_scale)
{
    OpenSteps open(counter_with(A_FULL_WEEK));
    EXPECT_EQ(open.app.number(), "5250");
    EXPECT_TRUE(open.app.rows() == (Rows{ "Mon 4000", "Tue 12000", "Wed 6000", "Thu 0", "Fri 3000", "Sat 9000", "Sun 5250" }));
    EXPECT_TRUE(open.app.fills() == (Fills{ 333, 1000, 500, 0, 250, 750, 437 }));
    EXPECT_FALSE(is_seen(open.app.button()));
}

TEST(steps_page_makes_today_stand_out)
{
    OpenSteps open(counter_with(A_FULL_WEEK));
    const auto color_of = [&open](size_t day) { return lv_obj_get_style_text_color(lv_obj_get_child(open.app.day(day), 0), LV_PART_MAIN); };
    EXPECT_TRUE(lv_color_eq(color_of(6), UI_COLOR_TEXT_PRIMARY));
    EXPECT_TRUE(lv_color_eq(color_of(5), UI_COLOR_TEXT_SECONDARY));
}

TEST(steps_page_says_nothing_of_days_on_which_nobody_counted)
{
    OpenSteps open(counter_with({ 7 }));
    EXPECT_TRUE(open.app.rows() == (Rows{ "Mon --", "Tue --", "Wed --", "Thu --", "Fri --", "Sat --", "Sun 7" }));
    EXPECT_TRUE(open.app.fills() == (Fills{ 0, 0, 0, 0, 0, 0, 1000 }));
}

TEST(steps_page_with_no_step_yet_has_empty_bars)
{
    OpenSteps open(counter_with({ 0 }));
    EXPECT_EQ(open.app.number(), "0");
    EXPECT_EQ(open.app.rows().back(), "Sun 0");
    EXPECT_TRUE(open.app.fills() == Fills(7, 0));
}

/* 9,999,999 is the most that steps.json holds. The width a label has must be the width its words need. */
TEST(steps_page_has_room_for_very_large_numbers_and_every_name)
{
    OpenSteps open(counter_with({ 9999999, 8888888, 10000, 9999999, 100000, 4444444, 9999999 }));
    lv_obj_update_layout(open.app.page());
    for (size_t day = 0; day < LastDays::COUNT; day++) {
        for (const int32_t column : { 0, 2 }) {
            lv_obj_t *const label = lv_obj_get_child(open.app.day(day), column);
            const int32_t given = lv_obj_get_width(label);
            lv_obj_set_width(label, LV_SIZE_CONTENT);
            lv_obj_update_layout(label);
            EXPECT_TRUE(lv_obj_get_width(label) <= given);
        }
    }
    EXPECT_EQ(open.app.fills()[0], 1000);
    EXPECT_EQ(open.app.fills()[2], 1);
    EXPECT_TRUE(lv_obj_get_width(open.app.today()) <= lv_obj_get_content_width(open.app.page()));
}

/* As the watch is worn, with the real page: a person sees all days without scrolling. */
TEST(steps_page_fits_on_the_screen)
{
    const OnBoard on_its_side(Board::UltraOnItsSide);
    FakeCounter counter = counter_with(A_FULL_WEEK);
    lv_obj_t *const content = ui_create_app_page(lv_screen_active(), "Steps", [](lv_event_t *) {});
    AppInstance app = create_screen(counter);
    app.screen->build(content);
    lv_obj_update_layout(content);
    EXPECT_TRUE(lv_obj_get_scroll_bottom(content) <= 0);         /* negative: room that is left */
    app.screen.reset();
    ui_destroy_app_page(content);
}

TEST(steps_page_bars_all_begin_and_end_at_the_same_place)
{
    OpenSteps open(counter_with({ 9999999, 1, std::nullopt, 20, 300, 4000, 50000 }));
    lv_area_t first;
    lv_obj_get_coords(open.app.bar(0), &first);
    EXPECT_TRUE(lv_area_get_width(&first) > 100);
    for (size_t day = 1; day < LastDays::COUNT; day++) {
        lv_area_t area;
        lv_obj_get_coords(open.app.bar(day), &area);
        EXPECT_EQ(area.x1, first.x1);
        EXPECT_EQ(area.x2, first.x2);
    }
}

TEST(steps_page_follows_within_a_second_also_over_midnight)
{
    OpenSteps open(counter_with({ 100 }));
    open.counter.has({ 130 });
    open.app.run(1100);
    EXPECT_EQ(open.app.number(), "130");
    EXPECT_EQ(open.app.rows().back(), "Sun 130");
    open.counter.has({ 130, 0 });
    open.counter.days->today++;
    open.app.run(1100);
    EXPECT_EQ(open.app.number(), "0");
    EXPECT_EQ(open.app.rows()[5], "Sun 130");
    EXPECT_EQ(open.app.rows()[6], "Mon 0");
}

TEST(steps_page_stands_in_the_dark_and_is_right_at_once_with_the_light)
{
    OpenSteps open(counter_with({ 100 }));
    open.app.power->screen_off();
    open.counter.has({ 900 });
    open.counter.times_asked = 0;
    open.app.run(5000);
    EXPECT_EQ(open.counter.times_asked, 0);
    EXPECT_EQ(open.app.number(), "100");
    open.app.power->screen_on();
    EXPECT_EQ(open.app.number(), "900");
    EXPECT_EQ(open.app.rows().back(), "Sun 900");
    open.counter.has({ 901 });
    open.app.run(1100);
    EXPECT_EQ(open.app.number(), "901");
}

TEST(steps_page_without_a_date_shows_the_number_and_no_days)
{
    FakeCounter counter;
    counter.number = 8;
    OpenSteps open(counter);
    EXPECT_EQ(open.app.number(), "8");
    EXPECT_FALSE(is_seen(open.app.days()));
    open.counter.has({ 8 });
    open.app.run(1100);
    EXPECT_EQ(open.app.rows().back(), "Sun 8");
}

TEST(steps_page_with_a_sensor_that_is_not_ready_has_no_number_but_the_days)
{
    FakeCounter counter = counter_with(A_FULL_WEEK);
    counter.number.reset();
    OpenSteps open(counter);
    EXPECT_EQ(open.app.number(), "--");
    EXPECT_EQ(open.app.rows().size(), 7u);
}

TEST(steps_page_with_the_counter_off_says_so_and_switches_it_on)
{
    FakeCounter counter = counter_with(A_FULL_WEEK);
    counter.on = false;
    OpenSteps open(counter);
    open.app.run(TOAST_GOES_MS);                            /* of the test before */
    EXPECT_TRUE(is_seen(find_text(open.app.page(), "Counting steps is switched off.")));
    EXPECT_EQ(open.app.number(), "");
    EXPECT_TRUE(open.app.rows().empty());
    EXPECT_TRUE(is_seen(find_text(open.app.button(), "Count steps")));
    open.app.tap_button();
    EXPECT_EQ(open.counter.times_switched_on, 1);
    EXPECT_EQ(open.app.number(), "5250");                   /* at once */
    EXPECT_EQ(open.app.rows().size(), 7u);
    EXPECT_FALSE(is_seen(open.app.button()));
    EXPECT_TRUE(find_text(lv_layer_top(), "The switch was not saved") == nullptr);
}

TEST(steps_page_tells_when_the_switch_was_not_saved_and_counts)
{
    FakeCounter counter = counter_with(A_FULL_WEEK);
    counter.on = counter.can_save = false;
    OpenSteps open(counter);
    open.app.tap_button();
    EXPECT_TRUE(find_text(lv_layer_top(), "The switch was not saved") != nullptr);
    EXPECT_EQ(open.app.number(), "5250");
    open.app.run(TOAST_GOES_MS);
}

/* From the desktop or a rule, say. */
TEST(steps_page_follows_a_switch_that_somebody_else_used)
{
    OpenSteps open(counter_with(A_FULL_WEEK));
    open.counter.on = false;
    open.app.run(1100);
    EXPECT_TRUE(is_seen(open.app.button()));
    EXPECT_EQ(open.app.number(), "");
    open.counter.on = true;
    open.app.run(1100);
    EXPECT_FALSE(is_seen(open.app.button()));
    EXPECT_EQ(open.app.number(), "5250");
}
#endif /* LVGL_HOST_TEST */
