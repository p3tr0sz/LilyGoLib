#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  lifecycle_test_station_log.cpp
 * @brief Host tests for station_log: a watch away from its network does not fill the log.
 */
#include "host_test.h"

#include "../lifecycle/station_log.h"

TEST(station_log_a_day_away_takes_a_few_lines)
{
    StationLog log;
    int lines = log.tell_failure(200) ? 1 : 0;           /* the loss */
    for (int i = 0; i < 4 * 60 * 24; i++) {
        if (log.tell_join()) lines++;
        if (log.tell_failure(201)) lines++;
    }
    EXPECT_EQ(lines, 4);
    EXPECT_EQ(log.back_on_the_network(), 5760u);
}

TEST(station_log_tells_a_failure_with_a_new_reason)
{
    StationLog log;
    EXPECT_TRUE(log.tell_failure(201));
    EXPECT_FALSE(log.tell_failure(201));
    EXPECT_TRUE(log.tell_failure(15));
    EXPECT_TRUE(log.tell_failure(StationLog::no_result));
    EXPECT_TRUE(log.tell_failure(StationLog::refused));
}

TEST(station_log_two_reasons_in_turn_do_not_fill_the_log)
{
    StationLog log;
    int lines = 0;
    for (int i = 0; i < 100; i++) {
        if (log.tell_failure(StationLog::no_result)) lines++;
        if (log.tell_failure(8)) lines++;
        if (log.tell_join()) lines++;
    }
    EXPECT_EQ(lines, 3);
}

TEST(station_log_tells_the_first_loss_after_every_return)
{
    StationLog log;
    for (int i = 0; i < 3; i++) {
        EXPECT_TRUE(log.tell_failure(200));
        EXPECT_TRUE(log.tell_join());
        EXPECT_EQ(log.back_on_the_network(), 1u);
    }
}

TEST(station_log_starts_over_for_another_network)
{
    StationLog log;
    log.tell_failure(201);
    log.tell_join();
    log.start_over();
    EXPECT_TRUE(log.tell_join());
    EXPECT_TRUE(log.tell_failure(201));
    EXPECT_EQ(log.back_on_the_network(), 1u);
}

TEST(station_log_does_not_tell_a_reason_it_cannot_keep)
{
    StationLog log;
    EXPECT_FALSE(log.tell_failure(StationLog::refused + 1));
}

#endif /* LIFECYCLE_HOST_TEST */
