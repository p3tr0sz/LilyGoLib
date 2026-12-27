#if defined(LVGL_HOST_TEST)
/**
 * @file  dial_screen_closing_test.cpp
 * @brief The screen gives the sensor and everything else back, from every state it can be closed in.
 */
#include "open_sensor.h"
#include "tools/host_test.h"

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
