#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  motion_values_test.cpp
 * @brief Host tests for which values of the sensor are shown, and how old they are.
 */
#include "tools/host_test.h"

#include "fake_motion_part.h"

TEST(motion_snapshot_has_the_newest_values_and_their_age)
{
    FakeMotion watch;
    const MotionSubscription app(watch.sensor);
    EXPECT_FALSE(app.read().is_valid);                      /* on, but nothing measured yet */
    watch.part.measure(10, 20, 30);
    watch.wait(15);
    watch.part.measure(-1.5f, -90, 179.9f);
    watch.part.reading.acceleration = Acceleration{ 1, 2, 3 };
    watch.wait(40);
    const MotionSnapshot now = app.read();
    EXPECT_TRUE(now.is_valid);
    EXPECT_EQ(now.roll, -1.5f);
    EXPECT_EQ(now.pitch, -90.0f);
    EXPECT_EQ(now.heading, 179.9f);
    EXPECT_EQ(now.age_ms, 40u);
    EXPECT_TRUE(now.acceleration && now.acceleration->x == 1 && now.acceleration->y == 2 && now.acceleration->z == 3);
}

TEST(motion_snapshot_tells_the_age_across_the_wrap_of_the_clock)
{
    FakeMotion watch;
    FakeMotionPart::now_ms = UINT32_MAX - 4;
    const MotionSubscription app(watch.sensor);
    watch.part.measure(1, 2, 3);
    watch.wait(10);
    EXPECT_EQ(app.read().age_ms, 10u);
}

TEST(motion_snapshot_does_not_show_what_was_measured_before_the_sensor_was_switched_on)
{
    FakeMotion watch;
    {
        const MotionSubscription app(watch.sensor);
        watch.part.measure(11, 22, 33);
        EXPECT_TRUE(app.read().is_valid);
    }
    EXPECT_FALSE(watch.sensor.read().is_valid);
    const MotionSubscription again(watch.sensor);
    EXPECT_FALSE(again.read().is_valid);
    EXPECT_EQ(again.read().roll, 0.0f);
    watch.part.measure(44, 55, 66);
    EXPECT_TRUE(again.read().is_valid);
    EXPECT_EQ(again.read().roll, 44.0f);
}

TEST(motion_snapshot_for_a_second_user_is_there_at_once)
{
    FakeMotion watch;
    watch.sensor.add_user();
    watch.part.measure(7, 8, 9);
    const MotionSubscription app(watch.sensor);
    EXPECT_TRUE(app.read().is_valid);
}

TEST(motion_snapshot_of_a_sensor_without_angles_has_its_acceleration)
{
    FakeMotion watch;
    const MotionSubscription app(watch.sensor);
    watch.part.reading.acceleration = Acceleration{ 0, 0, 9.81f };
    EXPECT_FALSE(app.read().is_valid);
    EXPECT_TRUE(app.read().acceleration.has_value());
}
#endif
