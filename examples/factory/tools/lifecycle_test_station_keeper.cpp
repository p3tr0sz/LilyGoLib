#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  lifecycle_test_station_keeper.cpp
 * @brief Host tests for station_keeper: rejoin after a drop, with a grace time and a retry time.
 */
#include "host_test.h"

#include "../lifecycle/station_keeper.h"

static bool s_should, s_connected;
static int s_joins;
static bool should_be_on(void) { return s_should; }
static bool connected(void) { return s_connected; }
static void join(void) { s_joins++; }

static station_keeper_t fresh(bool should, bool is_connected)
{
    s_should = should;
    s_connected = is_connected;
    s_joins = 0;
    station_keeper_t keeper = STATION_KEEPER_INIT(should_be_on, connected, join, 5000, 15000);
    return keeper;
}

TEST(keeper_leaves_a_connected_station_alone)
{
    station_keeper_t k = fresh(true, true);
    for (uint32_t t = 0; t < 60000; t += 1000) EXPECT_FALSE(station_keeper_poll(&k, t));
    EXPECT_TRUE(s_joins == 0);
}

TEST(keeper_does_nothing_while_the_station_should_be_off)
{
    station_keeper_t k = fresh(false, false);
    for (uint32_t t = 0; t < 60000; t += 1000) EXPECT_FALSE(station_keeper_poll(&k, t));
    EXPECT_TRUE(s_joins == 0);
}

TEST(keeper_joins_once_the_grace_time_has_passed)
{
    station_keeper_t k = fresh(true, false);
    EXPECT_FALSE(station_keeper_poll(&k, 1000));     /* seen down */
    EXPECT_FALSE(station_keeper_poll(&k, 5999));     /* 4999 ms down */
    EXPECT_TRUE(station_keeper_poll(&k, 6000));
    EXPECT_TRUE(s_joins == 1);
}

TEST(keeper_retries_only_after_the_retry_time)
{
    station_keeper_t k = fresh(true, false);
    station_keeper_poll(&k, 0);
    EXPECT_TRUE(station_keeper_poll(&k, 5000));
    EXPECT_FALSE(station_keeper_poll(&k, 19999));
    EXPECT_TRUE(station_keeper_poll(&k, 20000));
    EXPECT_TRUE(s_joins == 2);
}

TEST(keeper_starts_over_after_the_station_is_back)
{
    station_keeper_t k = fresh(true, false);
    station_keeper_poll(&k, 0);
    EXPECT_TRUE(station_keeper_poll(&k, 5000));
    s_connected = true;
    EXPECT_FALSE(station_keeper_poll(&k, 6000));
    s_connected = false;                              /* drops again: a new grace time */
    EXPECT_FALSE(station_keeper_poll(&k, 7000));
    EXPECT_FALSE(station_keeper_poll(&k, 11999));
    EXPECT_TRUE(station_keeper_poll(&k, 12000));
    EXPECT_TRUE(s_joins == 2);
}

TEST(keeper_a_short_drop_inside_the_grace_time_joins_nothing)
{
    station_keeper_t k = fresh(true, false);
    station_keeper_poll(&k, 0);
    station_keeper_poll(&k, 3000);
    s_connected = true;
    station_keeper_poll(&k, 4000);
    EXPECT_TRUE(s_joins == 0);
}

TEST(keeper_turned_off_while_down_forgets_the_drop)
{
    station_keeper_t k = fresh(true, false);
    station_keeper_poll(&k, 0);
    s_should = false;
    station_keeper_poll(&k, 4000);
    s_should = true;
    EXPECT_FALSE(station_keeper_poll(&k, 6000));      /* down is counted from here */
    EXPECT_FALSE(station_keeper_poll(&k, 10999));
    EXPECT_TRUE(station_keeper_poll(&k, 11000));
}

TEST(keeper_works_across_the_clock_wrap)
{
    station_keeper_t k = fresh(true, false);
    station_keeper_poll(&k, 0xFFFFF000u);
    EXPECT_FALSE(station_keeper_poll(&k, 0xFFFFFF00u));
    EXPECT_TRUE(station_keeper_poll(&k, 0x00000400u));    /* 5120 ms later */
}

#endif /* LIFECYCLE_HOST_TEST */
