#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  lifecycle_test_station_access_point.cpp
 * @brief Host tests for station_recovery: when the watch opens and closes its own access point,
 *        also after a pause for Bluetooth and after sleep.
 */
#include "host_test.h"
#include "lifecycle_test_station_fixture.h"

/* ---------------------------------------------------------------- a pause for Bluetooth */

TEST(recovery_a_pause_starts_the_access_point_time_again)
{
    Station s;
    s.join();
    s.run(10);                                   /* off the network before the pause as well */
    s.pause(60);
    s.join();
    s.run_without_a_network(19);
    EXPECT_EQ(s.opened, 0);
    s.run_without_a_network(10);
    EXPECT_EQ(s.opened, 1);
}

TEST(recovery_short_pauses_in_a_row_open_no_access_point)
{
    Station s;
    for (int i = 0; i < 10; i++) {
        s.join();
        s.run(8);
        s.pause(3);
    }
    EXPECT_EQ(s.opened, 0);
    EXPECT_EQ(s.joins, 10);
}

TEST(recovery_a_pause_with_the_access_point_open_starts_over)
{
    Station s;
    s.run_without_a_network(40);
    EXPECT_EQ(s.opened, 1);
    s.pause(30);
    s.run(15);
    EXPECT_EQ(s.opened, 1);
    s.run_without_a_network(20);
    EXPECT_EQ(s.opened, 2);
}

/* ---------------------------------------------------------------- the access point */

TEST(recovery_opens_the_access_point_without_a_known_network)
{
    Station s;
    s.wanted = false;                            /* no network saved: nobody asked for a join */
    s.run(20);
    EXPECT_EQ(s.opened, 0);
    s.run(1);
    EXPECT_EQ(s.opened, 1);
    s.run(600);
    EXPECT_EQ(s.opened, 1);
}

TEST(recovery_opens_the_access_point_while_joins_fail)
{
    Station s;
    s.join();
    s.run_without_a_network(25);
    EXPECT_EQ(s.opened, 1);
}

TEST(recovery_the_access_point_waits_for_a_join_but_not_long)
{
    Station s;
    s.join();
    s.run(29);
    EXPECT_EQ(s.opened, 0);
    s.run(1);
    EXPECT_EQ(s.opened, 1);
}

TEST(recovery_the_access_point_does_not_open_over_a_join_from_phone_setup)
{
    Station s;                                   /* long without a network, then setup has the radio */
    s.wanted = false;
    s.run(15);
    s.web_desktop = false;
    s.run(60);
    s.join();
    s.run(3);
    s.wanted = s.web_desktop = true;             /* setup is closed */
    s.run(26);
    EXPECT_EQ(s.opened, 0);
    s.recovery.got_address();
    s.run(30);
    EXPECT_EQ(s.opened, 0);
}

TEST(recovery_closes_an_unused_access_point_when_the_network_is_back)
{
    Station s;
    s.run_without_a_network(40);
    s.recovery.got_address();
    s.run(5);
    EXPECT_EQ(s.closed, 1);
    EXPECT_EQ(s.opened, 1);
}

TEST(recovery_keeps_an_access_point_that_is_in_use_until_it_is_free)
{
    Station s;
    s.run(40);
    s.access_point = AccessPoint::InUse;
    s.recovery.got_address();
    s.run(30);
    EXPECT_EQ(s.closed, 0);
    s.access_point = AccessPoint::Open;
    s.run(1);
    EXPECT_EQ(s.closed, 1);
}

TEST(recovery_goes_on_joining_while_the_access_point_is_open)
{
    Station s;
    s.join();
    s.run_without_a_network(25);
    const int before = s.joins;
    s.run_without_a_network(60);
    EXPECT_EQ(s.joins, before + 4);
}

TEST(recovery_a_new_loss_starts_the_access_point_time_again)
{
    Station s = connected_station();
    for (int i = 0; i < 5; i++) {                /* back so briefly that no one asked meanwhile */
        s.lose();
        s.run(12);
        s.recovery.got_address();
    }
    EXPECT_EQ(s.opened, 0);
}

/* ---------------------------------------------------------------- sleep and the clock */

TEST(recovery_time_asleep_does_not_open_the_access_point)
{
    Station s;
    s.join();
    s.run_without_a_network(10);
    s.now += 9 * 60000;                          /* screen off: light sleep, nothing runs */
    s.run(1);
    EXPECT_EQ(s.last_join, s.now);               /* looks for the network at once */
    s.run(15);
    EXPECT_EQ(s.opened, 0);
}

static void sleep_in_the_middle_of_a_join(Station &s)
{
    s.join();
    s.run(2);
    s.now += 12000;                              /* the driver may never report that join */
    s.run(1);
    EXPECT_EQ(s.joins, 2);
    s.run(40);
    EXPECT_EQ(s.joins, 2);
}

TEST(recovery_joins_at_once_after_a_wake_in_the_middle_of_a_join)
{
    Station s;
    sleep_in_the_middle_of_a_join(s);
}

TEST(recovery_joins_at_once_after_a_wake_without_the_web_desktop)
{
    Station s;
    s.web_desktop = false;                       /* nobody asks for the access point */
    sleep_in_the_middle_of_a_join(s);
}

TEST(recovery_joins_at_once_after_a_wake_between_two_joins)
{
    Station s;
    s.join();
    s.lose();                                    /* the next one is 15 seconds away */
    s.run(1);
    s.now += 11000;
    s.run(1);
    EXPECT_EQ(s.joins, 2);
}

TEST(recovery_the_access_point_waits_for_a_join_across_the_clock_wrap)
{
    for (uint32_t before = 0; before < 40000; before += 1000) {
        Station s(0u - before - 500);
        s.join();
        s.run(29);
        EXPECT_EQ(s.opened, 0);
        s.run(1);
        EXPECT_EQ(s.opened, 1);
    }
}

TEST(recovery_works_across_the_clock_wrap)
{
    for (uint32_t before = 0; before < 60000; before += 1000) {
        Station s = connected_station(0u - before - 500);
        s.lose();
        const uint32_t lost = s.now;
        s.run(5);
        EXPECT_EQ(s.joins, 1);
        s.run_without_a_network(30);
        EXPECT_EQ(s.joins, 3);
        EXPECT_EQ(s.opened, 1);
        EXPECT_TRUE(s.opened_at - lost >= 20000 && s.opened_at - lost <= 31000);
    }
}

#endif /* LIFECYCLE_HOST_TEST */
