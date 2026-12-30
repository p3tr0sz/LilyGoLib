#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  duty_cycle_test.cpp
 * @brief How much was sent within the hour, also when the clock starts again at 0.
 */
#include "apps/mesh/domain/duty_cycle.h"

#include "tools/host_test.h"

using namespace mesh;

static constexpr uint32_t MINUTE_MS = 60 * 1000;

TEST(mesh_duty_cycle_allows_six_minutes_in_an_hour)
{
    DutyCycle duty;
    EXPECT_TRUE(duty.allows(0, 6 * MINUTE_MS, 10));
    EXPECT_FALSE(duty.allows(0, 6 * MINUTE_MS + 1, 10));
    duty.sent(0, 5 * MINUTE_MS);
    EXPECT_TRUE(duty.allows(0, MINUTE_MS, 10));
    EXPECT_FALSE(duty.allows(0, MINUTE_MS + 1, 10));
}

TEST(mesh_duty_cycle_knows_a_quarter_of_its_time)
{
    DutyCycle duty;
    duty.sent(0, 6 * MINUTE_MS / 4 - 1);
    EXPECT_TRUE(duty.has_used_less(0, 10, 4));
    duty.sent(0, 1);
    EXPECT_FALSE(duty.has_used_less(0, 10, 4));
    EXPECT_TRUE(duty.has_used_less(0, 10, 2));
}

TEST(mesh_duty_cycle_forgets_after_an_hour_and_never_before)
{
    DutyCycle duty;
    duty.sent(4 * MINUTE_MS, 1000);
    EXPECT_EQ(duty.used_ms(64 * MINUTE_MS), 1000u);
    EXPECT_EQ(duty.used_ms(65 * MINUTE_MS), 0u);
    duty.sent(66 * MINUTE_MS, 1000);
    EXPECT_EQ(duty.used_ms(500 * MINUTE_MS), 0u);
}

TEST(mesh_duty_cycle_counts_on_when_the_clock_passes_its_end)
{
    DutyCycle duty;
    const uint32_t before_end = 0u - MINUTE_MS;
    duty.used_ms(0x7FFFFFFF);
    duty.sent(before_end, 1000);
    EXPECT_EQ(duty.used_ms(MINUTE_MS), 1000u);
    EXPECT_EQ(duty.used_ms(70 * MINUTE_MS), 0u);
}

TEST(mesh_duty_cycle_forgets_nothing_when_the_clock_goes_back)
{
    DutyCycle duty;
    duty.sent(50 * MINUTE_MS, 1000);
    EXPECT_EQ(duty.used_ms(MINUTE_MS), 1000u);
    EXPECT_EQ(duty.used_ms(60 * MINUTE_MS), 1000u);
}
#endif
