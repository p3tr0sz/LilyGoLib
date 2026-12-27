#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  missed_alarms_test.cpp
 * @brief Host tests for which missed alarms are to be told, and which notices are to be taken back.
 */
#include "tools/host_test.h"

#include "services/clock/missed_alarms.h"

namespace {

constexpr LocalMinute MONDAY = 30000000, TUESDAY = MONDAY + MINUTES_A_DAY;

size_t slot_to_tell(const MissedAlarms &missed)
{
    const std::optional<MissedAlarms::Missed> next = missed.to_tell();
    return next ? next->slot : 99;
}

}   // namespace

TEST(missed_alarm_is_to_tell_until_it_was_told_and_not_again)
{
    MissedAlarms missed;
    EXPECT_FALSE(missed.is_any());
    EXPECT_EQ(slot_to_tell(missed), 99u);
    EXPECT_TRUE(missed.add(3, MONDAY));
    EXPECT_TRUE(missed.add(3, MONDAY));
    EXPECT_TRUE(missed.is_to_tell(3));
    EXPECT_FALSE(missed.is_to_tell(2));
    EXPECT_EQ(slot_to_tell(missed), 3u);
    EXPECT_FALSE(missed.was_told(3, TUESDAY));
    EXPECT_TRUE(missed.was_told(3, MONDAY));
    EXPECT_FALSE(missed.was_told(3, MONDAY));
    EXPECT_FALSE(missed.is_to_tell(3));
    EXPECT_EQ(slot_to_tell(missed), 99u);
    EXPECT_FALSE(missed.add(3, MONDAY));
    EXPECT_TRUE(missed.is_any());
    EXPECT_TRUE(missed.add(3, TUESDAY));
    EXPECT_EQ(slot_to_tell(missed), 3u);
}

TEST(missed_alarms_are_told_oldest_first)
{
    MissedAlarms missed;
    missed.add(0, TUESDAY);
    missed.add(1, MONDAY);
    missed.add(2, TUESDAY);
    EXPECT_EQ(slot_to_tell(missed), 1u);
    missed.was_told(1, MONDAY);
    EXPECT_EQ(slot_to_tell(missed), 0u);
    missed.was_told(0, TUESDAY);
    EXPECT_EQ(slot_to_tell(missed), 2u);
    missed.was_told(2, TUESDAY);
    EXPECT_EQ(slot_to_tell(missed), 99u);
}

TEST(clock_that_goes_back_before_the_minute_drops_it_or_takes_its_notice_back)
{
    MissedAlarms missed;
    missed.add(0, MONDAY);
    missed.was_told(0, MONDAY);
    missed.add(1, MONDAY);
    missed.clock_went_back(MONDAY);
    EXPECT_TRUE(missed.is_to_tell(1));
    EXPECT_FALSE(missed.untrue_notice().has_value());
    missed.clock_went_back(MONDAY - 1);
    EXPECT_FALSE(missed.is_any());
    EXPECT_EQ(missed.untrue_notice(), std::optional<size_t>(0));
    EXPECT_TRUE(missed.add(0, MONDAY - 5));                 /* what is found now does not hide the untrue one */
    EXPECT_EQ(missed.untrue_notice(), std::optional<size_t>(0));
    missed.was_taken_back(0);
    EXPECT_FALSE(missed.untrue_notice().has_value());
}

TEST(notice_in_the_list_is_taken_back_also_when_the_alarm_was_missed_again_and_that_is_not_told_yet)
{
    MissedAlarms missed;
    missed.add(0, MONDAY);
    missed.was_told(0, MONDAY);
    missed.add(0, TUESDAY);
    missed.clock_went_back(TUESDAY - 1);                    /* only the second one is still to come */
    EXPECT_FALSE(missed.is_to_tell(0));
    EXPECT_FALSE(missed.untrue_notice().has_value());
    EXPECT_FALSE(missed.add(0, MONDAY));
    missed.add(0, TUESDAY);
    missed.clock_went_back(MONDAY - 1);
    EXPECT_FALSE(missed.is_any());
    EXPECT_EQ(missed.untrue_notice(), std::optional<size_t>(0));
}

TEST(alarm_that_rang_after_all_was_not_missed)
{
    MissedAlarms missed;
    missed.add(0, MONDAY);
    missed.add(1, MONDAY);
    missed.rang(0, TUESDAY);
    EXPECT_TRUE(missed.is_to_tell(0));
    missed.rang(0, MONDAY);
    EXPECT_FALSE(missed.is_to_tell(0));
    EXPECT_FALSE(missed.untrue_notice().has_value());
    missed.was_told(1, MONDAY);
    missed.rang(1, MONDAY);
    EXPECT_EQ(missed.untrue_notice(), std::optional<size_t>(1));
}
#endif /* LIFECYCLE_HOST_TEST */
