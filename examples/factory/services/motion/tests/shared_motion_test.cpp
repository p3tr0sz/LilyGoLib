#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  shared_motion_test.cpp
 * @brief Host tests for when the sensor is on, who counts as a user, and which values are shown.
 */
#include "tools/host_test.h"

#include "fake_motion_part.h"

#include <memory>

TEST(motion_sensor_is_on_while_at_least_one_subscription_lives)
{
    FakeMotion watch;
    EXPECT_FALSE(watch.part.on);
    {
        const MotionSubscription one(watch.sensor);
        EXPECT_TRUE(watch.part.on && one.is_on());
        {
            const MotionSubscription other(watch.sensor);
            EXPECT_TRUE(other.is_on());
        }
        EXPECT_TRUE(watch.part.on);
    }
    EXPECT_FALSE(watch.part.on || watch.sensor.is_on());
    EXPECT_EQ(watch.part.times_asked, 1);
    EXPECT_EQ(watch.part.times_off, 1);
}

TEST(motion_sensor_counts_subscriptions_and_the_old_functions_together)
{
    FakeMotion watch;
    auto app = std::make_unique<MotionSubscription>(watch.sensor);
    watch.sensor.add_user();
    app.reset();
    EXPECT_TRUE(watch.part.on);         /* the web still has it */
    app = std::make_unique<MotionSubscription>(watch.sensor);
    watch.sensor.remove_user();
    EXPECT_TRUE(watch.part.on);         /* the app still has it */
    app.reset();
    EXPECT_FALSE(watch.part.on);
    EXPECT_EQ(watch.part.times_asked, 1);
}

TEST(motion_sensor_opened_and_closed_20_times_is_off_again_or_on_for_the_other_user)
{
    FakeMotion watch;
    for (int round = 0; round < 20; round++) const MotionSubscription app(watch.sensor);
    EXPECT_FALSE(watch.part.on);
    EXPECT_EQ(watch.part.times_off, 20);
    watch.sensor.add_user();
    for (int round = 0; round < 20; round++) const MotionSubscription app(watch.sensor);
    EXPECT_TRUE(watch.part.on);
    watch.sensor.remove_user();
    EXPECT_FALSE(watch.part.on);
    EXPECT_EQ(watch.part.times_off, 21);
}

TEST(motion_sensor_ignores_one_who_leaves_without_having_come)
{
    FakeMotion watch;
    watch.sensor.remove_user();
    EXPECT_EQ(watch.part.times_off, 0);
    const MotionSubscription app(watch.sensor);
    EXPECT_TRUE(watch.part.on);
}

TEST(motion_sensor_that_refused_keeps_counting_so_the_first_to_leave_does_not_switch_it_off)
{
    FakeMotion watch;
    watch.part.refuses = true;
    auto first = std::make_unique<MotionSubscription>(watch.sensor);
    EXPECT_FALSE(first->is_on());
    watch.part.refuses = false;
    const MotionSubscription second(watch.sensor);          /* tries again at once */
    EXPECT_TRUE(second.is_on());
    first.reset();
    EXPECT_TRUE(watch.part.on && second.is_on());
}

TEST(motion_sensor_that_only_ever_refused_is_not_switched_off)
{
    FakeMotion watch;
    watch.part.refuses = true;
    { const MotionSubscription app(watch.sensor); }
    EXPECT_EQ(watch.part.times_off, 0);
}

TEST(motion_sensor_comes_on_by_itself_for_one_who_subscribed_before_it_was_ready)
{
    FakeMotion watch;
    watch.part.ready = false;
    const MotionSubscription app(watch.sensor);
    watch.wait(SharedMotion::TRY_AGAIN_MS);
    EXPECT_FALSE(app.read().is_valid || app.is_on());
    EXPECT_EQ(watch.part.times_asked, 0);                   /* the chip is left alone while it is prepared */
    watch.part.ready = true;
    watch.wait(SharedMotion::TRY_AGAIN_MS);
    app.read();
    EXPECT_TRUE(app.is_on() && watch.part.on);
    watch.part.measure(1, 2, 3);
    EXPECT_TRUE(app.read().is_valid);
}

TEST(motion_sensor_stays_on_when_one_from_before_it_was_ready_leaves_later)
{
    FakeMotion watch;
    watch.part.ready = false;
    auto early = std::make_unique<MotionSubscription>(watch.sensor);
    watch.part.ready = true;
    const MotionSubscription late(watch.sensor);
    early.reset();
    EXPECT_TRUE(watch.part.on && late.is_on());
}

TEST(motion_sensor_stays_off_when_the_only_user_left_before_it_was_ready)
{
    FakeMotion watch;
    watch.part.ready = false;
    { const MotionSubscription app(watch.sensor); }
    EXPECT_EQ(watch.part.times_off, 0);
    watch.part.ready = true;
    watch.wait(10 * SharedMotion::TRY_AGAIN_MS);
    EXPECT_FALSE(watch.sensor.read().is_valid);
    EXPECT_EQ(watch.part.times_asked, 0);
    { const MotionSubscription app(watch.sensor); EXPECT_TRUE(watch.part.on); }
    EXPECT_FALSE(watch.part.on);
}

TEST(motion_sensor_is_asked_again_once_a_second_also_when_the_clock_wraps_or_jumps_back)
{
    FakeMotion watch;
    watch.part.refuses = true;
    FakeMotionPart::now_ms = UINT32_MAX - 400;
    const MotionSubscription app(watch.sensor);
    for (int i = 0; i < 9; i++) {
        watch.wait(100);
        app.read();
    }
    EXPECT_EQ(watch.part.times_asked, 1);
    watch.wait(100);
    app.read();
    app.read();
    EXPECT_EQ(watch.part.times_asked, 2);
    FakeMotionPart::now_ms = 0;
    app.read();
    EXPECT_EQ(watch.part.times_asked, 2);
    watch.wait(SharedMotion::TRY_AGAIN_MS);
    app.read();
    EXPECT_EQ(watch.part.times_asked, 3);
}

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
