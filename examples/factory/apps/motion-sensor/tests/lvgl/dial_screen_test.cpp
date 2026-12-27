#if defined(LVGL_HOST_TEST)
/**
 * @file  dial_screen_test.cpp
 * @brief The screen on real LVGL, with a sensor the test moves: what it shows, and that it gives the sensor back from
 *        every state it can be closed in.
 */
#include "apps/motion-sensor/ui/dial_screen.h"
#include "tools/host_test.h"
#include "ui_kit/fonts.h"
#include "ui_kit/tests/lvgl/app_on_page.h"
#include "ui_kit/theme.h"

#include <new>

namespace {

/* The sensor of the watch. It outlives the screens. */
class TestSensor final : public MotionSensor {
public:
    MotionSnapshot read() override
    {
        reads++;
        if (has_no_memory) throw std::bad_alloc();      /* ends build() half-way: all widgets, but no timer */
        return shown;
    }
    bool is_on() const override { return users > 0 && answers; }
    void add_user() override { users++; }
    void remove_user() override { users--; }

    void hold(float roll, float pitch, float heading)
    {
        shown.is_valid = true;
        shown.roll = roll;
        shown.pitch = pitch;
        shown.heading = heading;
    }

    MotionSnapshot shown;
    bool answers = true, has_no_memory = false;
    int users = 0, reads = 0;
};

TestSensor s_sensor;

class OpenSensor : public AppOnPage {
public:
    OpenSensor()
    {
        s_sensor.shown = {};
        s_sensor.answers = true;
        AppInstance made = motion_sensor::create_dial_screen(s_sensor);
        theme = made.theme;
        power = made.power;
        open(std::move(made.screen));
    }

    lv_obj_t *dial() { return part(&lv_arc_class); }
    lv_obj_t *ball() { return lv_obj_get_child(dial(), 0); }
    lv_obj_t *message() { return find_text(page(), "The motion sensor does not answer."); }
    bool shows(const char *text) { return is_seen(find_text(page(), text)); }
    static bool is_seen(lv_obj_t *widget) { return widget && lv_obj_is_visible(widget); }

    /* The label under its name. */
    std::string number(const char *name)
    {
        lv_obj_t *caption = find_text(page(), name);
        return lv_label_get_text(lv_obj_get_sibling(caption, 1));
    }

    /* From the middle of the dial to that of the ball. */
    lv_point_t ball_place()
    {
        lv_area_t outer, inner;
        lv_obj_update_layout(page());
        lv_obj_get_coords(dial(), &outer);
        lv_obj_get_coords(ball(), &inner);
        return { (inner.x1 + inner.x2 - outer.x1 - outer.x2) / 2, (inner.y1 + inner.y2 - outer.y1 - outer.y2) / 2 };
    }

    void hold(float roll, float pitch, float heading)
    {
        s_sensor.hold(roll, pitch, heading);
        run(150);
    }

    ThemeListener *theme;
    PowerListener *power;
};

/* The same screen on a page of this height. */
class OnPageOfHeight final : public AppScreen {
public:
    explicit OnPageOfHeight(int32_t height)
        : height_(height), screen_(motion_sensor::create_dial_screen(s_sensor).screen) {}

    void build(lv_obj_t *root) override
    {
        lv_obj_set_height(root, height_);
        screen_->build(root);
    }

private:
    int32_t height_;
    std::unique_ptr<AppScreen> screen_;
};

struct Column {
    int32_t above, below, height_of_number;
};

Column column_on_page_of_height(int32_t height)
{
    AppOnPage app;
    app.open(std::make_unique<OnPageOfHeight>(height));
    lv_obj_update_layout(app.page());
    lv_obj_t *caption = find_text(app.page(), "Roll"), *numbers = lv_obj_get_parent(caption);
    lv_area_t column, card;
    lv_obj_get_coords(numbers, &column);
    lv_obj_get_coords(lv_obj_get_parent(numbers), &card);
    return { column.y1 - card.y1, card.y2 - column.y2, lv_obj_get_height(lv_obj_get_sibling(caption, 1)) };
}

}   // namespace

TEST(sensor_shows_dashes_until_the_first_value)
{
    OpenSensor app;
    app.run(1000);
    for (const char *name : { "Roll", "Pitch", "Heading" }) EXPECT_EQ(app.number(name), "--");
    EXPECT_FALSE(OpenSensor::is_seen(app.message()));
    app.hold(1.24f, -20, 359.96f);
    EXPECT_EQ(app.number("Roll"), "1.2");
    EXPECT_EQ(app.number("Pitch"), "-20.0");
    EXPECT_EQ(app.number("Heading"), "360.0");
}

TEST(sensor_shows_a_value_that_is_there_already_at_once)
{
    s_sensor.answers = true;
    s_sensor.hold(5, 6, 7);
    AppOnPage app;
    app.open(motion_sensor::create_dial_screen(s_sensor).screen);
    EXPECT_TRUE(find_text(app.page(), "5.0") && find_text(app.page(), "6.0") && find_text(app.page(), "7.0"));
    EXPECT_TRUE(find_text(app.page(), "--") == nullptr);
}

TEST(sensor_that_does_not_answer_gives_a_message_until_it_does)
{
    OpenSensor app;
    s_sensor.answers = false;
    app.run(150);
    EXPECT_TRUE(OpenSensor::is_seen(app.message()));
    EXPECT_FALSE(OpenSensor::is_seen(app.dial()) || app.shows("Roll") || app.shows("--"));
    s_sensor.answers = true;
    app.run(150);
    EXPECT_FALSE(OpenSensor::is_seen(app.message()));
    EXPECT_TRUE(OpenSensor::is_seen(app.dial()) && app.shows("Roll") && app.shows("--"));
}

TEST(sensor_moves_the_ball_and_keeps_it_on_the_dial)
{
    OpenSensor app;
    app.hold(-10, 30, 0);
    lv_point_t at = app.ball_place();
    EXPECT_TRUE(at.x == 30 && at.y == -20);
    for (float roll : { -180.0f, 0.0f, 180.0f }) {
        for (float pitch : { -90.0f, 0.0f, 90.0f }) {
            app.hold(roll, pitch, -180);
            at = app.ball_place();
            const int32_t free = (lv_obj_get_width(app.dial()) - lv_obj_get_width(app.ball())) / 2;
            EXPECT_TRUE(at.x * at.x + at.y * at.y < free * free);
        }
    }
}

TEST(sensor_has_room_for_the_largest_numbers)
{
    OpenSensor app;
    app.hold(-180, -90, -180);
    lv_area_t card, numbers, dial;
    lv_obj_update_layout(app.page());
    lv_obj_get_coords(lv_obj_get_parent(app.dial()), &card);
    lv_obj_get_coords(app.dial(), &dial);
    lv_obj_get_coords(lv_obj_get_parent(find_text(app.page(), "Heading")), &numbers);
    EXPECT_TRUE(dial.x1 >= card.x1 && dial.x2 < numbers.x1 && numbers.x2 <= card.x2);
}

TEST(sensor_has_smaller_numbers_only_on_a_card_too_low_for_the_large_ones)
{
    const Column high = column_on_page_of_height(360), low = column_on_page_of_height(200);
    EXPECT_EQ(high.height_of_number, lv_font_get_line_height(ui_symbol_font()));
    EXPECT_EQ(low.height_of_number, lv_font_get_line_height(ui_button_font()));
    EXPECT_TRUE(high.above >= 8 && high.below >= 8 && low.above >= 8 && low.below >= 8);
    printf("       room above and below: %d %d, on the low page %d %d\n", int(high.above), int(high.below), int(low.above), int(low.below));
}

TEST(sensor_stops_drawing_while_the_screen_is_dark_but_goes_on_measuring)
{
    OpenSensor app;
    app.hold(1, 1, 1);
    app.power->screen_off();
    const int reads = s_sensor.reads;
    app.hold(2, 2, 2);
    EXPECT_EQ(s_sensor.reads, reads);
    EXPECT_EQ(app.number("Roll"), "1.0");
    EXPECT_EQ(s_sensor.users, 1);
    app.power->screen_on();
    EXPECT_EQ(app.number("Roll"), "2.0");
    app.hold(3, 3, 3);
    EXPECT_EQ(app.number("Roll"), "3.0");
}

TEST(sensor_takes_the_colors_of_a_new_theme)
{
    OpenSensor app;
    const uint32_t before = ui_active_accent;
    ui_active_accent = 0xFF00FF;
    app.theme->theme_changed();
    lv_obj_t *roll = lv_obj_get_sibling(find_text(app.page(), "Roll"), 1);
    EXPECT_TRUE(lv_color_eq(lv_obj_get_style_text_color(roll, LV_PART_MAIN), UI_COLOR_ACCENT));
    EXPECT_TRUE(lv_color_eq(lv_obj_get_style_shadow_color(app.ball(), LV_PART_MAIN), UI_COLOR_ACCENT));
    ui_active_accent = before;
}

TEST(sensor_closes_properly_from_every_state)
{
    EXPECT_TRUE(closes_properly<OpenSensor>([](OpenSensor &) {}));
    EXPECT_TRUE(closes_properly<OpenSensor>([](OpenSensor &app) { app.hold(30, 30, 30); }));
    EXPECT_TRUE(closes_properly<OpenSensor>([](OpenSensor &app) { app.power->screen_off(); }));
    EXPECT_TRUE(closes_properly<OpenSensor>([](OpenSensor &app) {
        s_sensor.answers = false;
        app.run(150);
    }));
    EXPECT_EQ(s_sensor.users, 0);
}

TEST(sensor_is_given_back_when_the_screen_was_never_built_or_only_half)
{
    { const AppInstance unbuilt = motion_sensor::create_dial_screen(s_sensor); EXPECT_EQ(s_sensor.users, 1); }
    EXPECT_EQ(s_sensor.users, 0);

    const LeftBehind before = LeftBehind::now();
    s_sensor.has_no_memory = true;
    for (int round = 0; round < 20; round++) {
        AppOnPage app;
        bool is_built = true;
        try {
            app.open(motion_sensor::create_dial_screen(s_sensor).screen);
        } catch (const std::bad_alloc &) {
            is_built = false;
        }
        EXPECT_FALSE(is_built);
        app.close();
        EXPECT_EQ(s_sensor.users, 0);
    }
    s_sensor.has_no_memory = false;
    EXPECT_EQ(LeftBehind::now().timers, before.timers);
    EXPECT_EQ(LeftBehind::now().widgets, before.widgets);
}

TEST(sensor_stays_on_for_the_web_when_the_app_closes_and_the_other_way_round)
{
    s_sensor.add_user();
    EXPECT_TRUE(closes_properly<OpenSensor>([](OpenSensor &app) { app.hold(1, 2, 3); }));
    EXPECT_EQ(s_sensor.users, 1);
    {
        OpenSensor app;
        s_sensor.remove_user();
        EXPECT_EQ(s_sensor.users, 1);
        app.hold(4, 5, 6);
        EXPECT_EQ(app.number("Roll"), "4.0");
    }
    EXPECT_EQ(s_sensor.users, 0);
}
#endif
