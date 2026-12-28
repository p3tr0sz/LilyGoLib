#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  step_days_test.cpp
 * @brief Host tests for the day that steps belong to: midnight, steps read late, and a clock that jumps.
 */
#include "tools/host_test.h"

#include "kept.h"
#include "services/steps/step_days.h"

namespace {

constexpr int64_t MINUTE = 60, HOUR = 60 * MINUTE, DAY = 24 * HOUR;
constexpr int64_t TODAY = 20449 * DAY, TOMORROW = TODAY + DAY, YESTERDAY = TODAY - DAY;

/* Days whose clock shows `now`, after `steps` were walked then. */
StepDays walked_at(int64_t now, uint32_t steps)
{
    StepDays days;
    days.clock_shows(now);
    days.walked(steps, 0);
    return days;
}

}   // namespace

TEST(step_days_start_with_nothing)
{
    StepDays days;
    EXPECT_EQ(days.today(), 0u);
    EXPECT_TRUE(days.kept().today() == nullptr);
    days.clock_shows(TODAY);
    EXPECT_EQ(days.today(), 0u);
}

TEST(step_days_add_up_from_midnight_to_midnight)
{
    StepDays days = walked_at(TODAY, 5);                    /* the first second of the day */
    days.clock_shows(TOMORROW - 1);                         /* and the last */
    days.walked(7, 0);
    EXPECT_EQ(days.today(), 12u);
    days.clock_shows(TOMORROW);
    EXPECT_EQ(days.today(), 0u);
    days.walked(3, 0);
    EXPECT_EQ(days.today(), 3u);
}

TEST(step_days_tell_the_same_day_of_another_month_or_year_apart)
{
    for (const int64_t days_later : { 1, 31, 365, 366 }) {
        StepDays days = walked_at(TODAY + 8 * HOUR, 100);
        days.clock_shows(TODAY + 8 * HOUR + days_later * DAY);
        EXPECT_EQ(days.today(), 0u);
    }
}

TEST(steps_read_after_midnight_belong_to_the_day_they_were_walked_on)
{
    StepDays days = walked_at(TODAY + 20 * HOUR, 1000);
    days.clock_shows(TOMORROW + 7 * HOUR);
    days.walked(50, 7 * HOUR + 1);                          /* the last second before midnight */
    EXPECT_EQ(days.today(), 0u);
    days.walked(4, 7 * HOUR);                               /* midnight itself */
    days.walked(20, MINUTE);
    EXPECT_EQ(days.today(), 24u);
    days.clock_shows(TODAY + 23 * HOUR);                    /* where the late ones went to */
    EXPECT_EQ(days.today(), 1050u);
}

TEST(steps_walked_asleep_on_a_day_that_had_none_are_kept_for_it)
{
    for (const uint32_t steps_of_older_day : { 0, 1000 }) {
        StepDays days = walked_at(YESTERDAY, steps_of_older_day);
        days.clock_shows(TODAY + 20 * HOUR);
        days.clock_shows(TOMORROW + 7 * HOUR);
        days.walked(70, 8 * HOUR);
        days.walked(5, 8 * HOUR);
        EXPECT_EQ(days.today(), 0u);
        days.clock_shows(TODAY + 23 * HOUR);
        EXPECT_EQ(days.today(), 75u);
    }
}

/* Seven and thirty days ago; the watch may have slept that long. */
TEST(steps_from_before_the_last_seven_days_are_dropped)
{
    StepDays days = walked_at(TODAY, 1000);
    days.clock_shows(TOMORROW + HOUR);
    for (const int64_t days_ago : { 7, 30 }) days.walked(70, days_ago * DAY);
    EXPECT_TRUE(days.kept() == kept({ { StepDays::day_of(TOMORROW), 0 }, { StepDays::day_of(TODAY), 1000 } }));
    days.walked(70, 6 * DAY);
    EXPECT_EQ(days.kept().find(StepDays::day_of(TOMORROW) - 6)->steps, 70u);
}

TEST(clock_corrected_back_over_midnight_and_running_on_counts_every_step_once)
{
    StepDays days = walked_at(TOMORROW - MINUTE, 9000);
    days.clock_shows(TOMORROW + 10 * MINUTE);
    days.walked(40, 0);
    days.clock_shows(TOMORROW - 5 * MINUTE);                /* Network Time: it was 15 minutes ahead */
    EXPECT_EQ(days.today(), 9000u);
    days.walked(6, 0);
    EXPECT_EQ(days.today(), 9006u);
    days.clock_shows(TOMORROW + MINUTE);
    EXPECT_EQ(days.today(), 40u);
    EXPECT_EQ(days.kept().find(StepDays::day_of(TODAY))->steps, 9006u);
}

TEST(date_set_wrong_by_hand_and_right_again_finds_the_count_of_today)
{
    for (const int64_t wrong : { YESTERDAY, TOMORROW, TODAY - 400 * DAY, TODAY + 3000 * DAY }) {
        StepDays days = walked_at(TODAY + 9 * HOUR, 5000);
        days.clock_shows(wrong + 9 * HOUR);
        EXPECT_EQ(days.today(), 0u);
        days.walked(8, 0);
        days.clock_shows(TODAY + 9 * HOUR);
        EXPECT_EQ(days.today(), 5000u);
    }
}

TEST(several_wrong_dates_in_a_row_without_a_step_do_not_lose_today)
{
    StepDays days = walked_at(TODAY, 5000);
    for (const int64_t wrong : { YESTERDAY, TOMORROW, TOMORROW + DAY }) days.clock_shows(wrong);
    days.clock_shows(TODAY);
    EXPECT_EQ(days.today(), 5000u);
}

TEST(change_of_the_clock_within_the_day_changes_nothing)
{
    StepDays days = walked_at(TODAY + 9 * HOUR, 5000);
    for (const int64_t hour : { 0, 23, 9 }) {
        days.clock_shows(TODAY + hour * HOUR);
        EXPECT_EQ(days.today(), 5000u);
    }
}

TEST(steps_walked_before_the_date_is_known_belong_to_the_first_date)
{
    StepDays days;
    days.clock_shows(std::nullopt);
    days.walked(30, 0);
    EXPECT_EQ(days.today(), 30u);
    EXPECT_TRUE(days.kept().today() == nullptr);
    days.clock_shows(TODAY);
    EXPECT_EQ(days.today(), 30u);
    EXPECT_EQ(days.kept().today()->steps, 30u);
    days.clock_shows(TODAY + 1);                            /* once, not with each look */
    EXPECT_EQ(days.today(), 30u);
}

TEST(count_of_a_restart_goes_on_when_the_date_becomes_known)
{
    for (const int64_t later : { 0, 1 }) {
        StepDays days;
        days.restore(kept({ { StepDays::day_of(TODAY), 5000 } }));
        days.clock_shows(std::nullopt);
        days.walked(30, 0);
        EXPECT_EQ(days.today(), 5030u);
        days.clock_shows(TODAY + later * DAY + HOUR);
        EXPECT_EQ(days.today(), later ? 30u : 5030u);
    }
}

TEST(restored_days_are_found_again_by_their_date)
{
    StepDays days;
    days.restore(kept({ { StepDays::day_of(TODAY), 5000 }, { StepDays::day_of(YESTERDAY), 700 } }));
    EXPECT_EQ(days.today(), 5000u);
    days.clock_shows(YESTERDAY + HOUR);
    EXPECT_EQ(days.today(), 700u);
    days.clock_shows(TOMORROW);
    EXPECT_EQ(days.today(), 0u);
}
#endif
