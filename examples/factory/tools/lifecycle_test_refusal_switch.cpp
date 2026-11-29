#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  lifecycle_test_refusal_switch.cpp
 * @brief Host tests for refusal_switch: an armed name refuses exactly once.
 */
#include "host_test.h"

#include "../lifecycle/refusal_switch.h"

TEST(armed_name_refuses_once)
{
    refusal_switch_clear();
    refusal_switch_arm("Bluetooth");
    EXPECT_TRUE(refusal_switch_take("Bluetooth"));
    EXPECT_FALSE(refusal_switch_take("Bluetooth"));
}

TEST(unarmed_names_never_refuse)
{
    refusal_switch_clear();
    refusal_switch_arm("Bluetooth");
    EXPECT_FALSE(refusal_switch_take("NFC"));
    EXPECT_FALSE(refusal_switch_take(""));
    EXPECT_FALSE(refusal_switch_take(nullptr));
    EXPECT_TRUE(refusal_switch_take("Bluetooth"));
}

TEST(arming_twice_still_refuses_once)
{
    refusal_switch_clear();
    refusal_switch_arm("NFC");
    refusal_switch_arm("NFC");
    EXPECT_TRUE(refusal_switch_take("NFC"));
    EXPECT_FALSE(refusal_switch_take("NFC"));
}

TEST(four_names_can_be_armed_a_fifth_is_ignored)
{
    refusal_switch_clear();
    const char *names[] = { "A", "B", "C", "D", "E" };
    for (const char *n : names) refusal_switch_arm(n);
    for (int i = 0; i < 4; i++) EXPECT_TRUE(refusal_switch_take(names[i]));
    EXPECT_FALSE(refusal_switch_take("E"));
}

TEST(clear_disarms_everything)
{
    refusal_switch_arm("Bluetooth");
    refusal_switch_clear();
    EXPECT_FALSE(refusal_switch_take("Bluetooth"));
}

#endif /* LIFECYCLE_HOST_TEST */
