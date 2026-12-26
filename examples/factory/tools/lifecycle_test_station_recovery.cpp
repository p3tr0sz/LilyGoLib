#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  lifecycle_test_station_recovery.cpp
 * @brief Host tests for station_recovery: when the station joins its network again.
 */
#include "host_test.h"
#include "lifecycle_test_station_fixture.h"

TEST(recovery_leaves_a_connected_station_alone)
{
    Station s = connected_station();
    s.run(120);
    EXPECT_EQ(s.asked_to_join, 0);
    EXPECT_EQ(s.opened, 0);
}

TEST(recovery_joins_five_seconds_after_a_loss)
{
    Station s = connected_station();
    s.lose();
    s.run(4);
    EXPECT_EQ(s.joins, 0);
    s.run(1);
    EXPECT_EQ(s.joins, 1);
}

TEST(recovery_does_not_interrupt_a_join_slower_than_the_retry_time)
{
    Station s = connected_station();
    s.lose();
    s.run(5);
    s.run(40);
    EXPECT_EQ(s.joins, 1);
    s.recovery.got_address();
    s.run(60);
    EXPECT_EQ(s.joins, 1);
}

TEST(recovery_gives_up_a_join_without_a_result)
{
    Station s = connected_station();
    s.lose();
    s.run(5);
    s.run(44);
    EXPECT_EQ(s.joins, 1);
    s.run(1);
    EXPECT_EQ(s.joins, 2);
    EXPECT_EQ(s.given_up, 1);
}

TEST(recovery_joins_every_fifteen_seconds_while_joins_fail)
{
    Station s;                                   /* wrong password, or the network is not there */
    s.join();
    s.run_without_a_network(14);
    EXPECT_EQ(s.joins, 1);
    s.run_without_a_network(1);
    EXPECT_EQ(s.joins, 2);
    s.run_without_a_network(15 * 10);
    EXPECT_EQ(s.joins, 12);
    EXPECT_EQ(s.given_up, 0);
}

TEST(recovery_waits_five_seconds_after_a_late_failure)
{
    Station s;                                   /* a wrong password can take this long to show */
    s.join();
    s.run(20);
    s.lose();
    s.run(4);
    EXPECT_EQ(s.joins, 1);
    s.run(1);
    EXPECT_EQ(s.joins, 2);
}

TEST(recovery_a_loss_during_a_join_ends_that_join)
{
    Station s;                                   /* on the network but without an address yet */
    s.join();
    s.run(12);
    s.lose();
    s.run(5);
    EXPECT_EQ(s.joins, 2);
}

TEST(recovery_leaving_the_old_network_does_not_end_the_new_join)
{
    Station s = connected_station();
    s.join();                                    /* the user picks another network */
    s.recovery.left(s.now);
    s.run(40);
    EXPECT_EQ(s.joins, 1);
}

TEST(recovery_joins_after_the_station_was_made_to_leave)
{
    Station s = connected_station();
    s.recovery.left(s.now);
    s.recovery.left(s.now + 1);                  /* reported twice: the radio stopped too */
    s.run(5);
    EXPECT_EQ(s.joins, 1);
}

TEST(recovery_lets_the_core_finish_its_own_second_join)
{
    StationRecovery fresh;
    fresh.join_started(1000, "home");
    fresh.disconnected(4000, { 200, "home", false });                         /* the core joins again here, once */
    for (uint32_t t = 5000; t < 49000; t += 1000) EXPECT_TRUE(fresh.next_join(t) == NextJoin::Wait);
    fresh.disconnected(49000, { 200, "home", false });
    EXPECT_TRUE(fresh.next_join(53999) == NextJoin::Wait);
    EXPECT_TRUE(fresh.next_join(54000) == NextJoin::Join);
}

TEST(recovery_tries_again_after_a_refused_join)
{
    Station s;                                   /* no memory to start the radio */
    s.join();
    s.recovery.join_refused(s.now);
    s.run(14);
    EXPECT_EQ(s.joins, 1);
    s.run(1);
    EXPECT_EQ(s.joins, 2);
}

TEST(recovery_without_a_saved_network_asks_only_every_fifteen_seconds)
{
    Station s;
    s.network_saved = false;
    s.run(1 + 15 * 4);
    EXPECT_EQ(s.asked_to_join, 4);
}

TEST(recovery_without_a_saved_network_asks_fifteen_seconds_after_a_join_without_a_result)
{
    Station s;
    s.join();                                    /* a network the user picked, never saved */
    s.network_saved = false;
    s.run(45);
    EXPECT_EQ(s.given_up, 1);
    s.run(14);
    EXPECT_EQ(s.asked_to_join, 1);
    s.run(1);
    EXPECT_EQ(s.asked_to_join, 2);
}

TEST(recovery_does_not_join_while_wifi_is_switched_off)
{
    Station s;
    s.join();
    s.run(2);
    s.wanted = false;                            /* in the middle of a join */
    s.recovery.left(s.now);
    s.run(120);
    EXPECT_EQ(s.asked_to_join, 0);
}

TEST(recovery_joins_soon_after_a_loss_the_core_did_not_notice)
{
    StationRecovery fresh;                       /* the first loss since start-up */
    fresh.join_started(1000, "home");
    fresh.got_address();
    fresh.disconnected(50000, { 2, "home", true });              /* the core's own join does nothing then */
    EXPECT_TRUE(fresh.next_join(54999) == NextJoin::Wait);
    EXPECT_TRUE(fresh.next_join(55000) == NextJoin::Join);
    fresh.join_started(55000, "home");
    fresh.disconnected(58000, { 200, "home", false });                        /* and there will not be another one */
    EXPECT_TRUE(fresh.next_join(70000) == NextJoin::Join);
}

TEST(recovery_a_late_failure_of_the_join_before_does_not_end_the_new_one)
{
    Station s;
    s.join();
    s.run(9);
    s.recovery.join_started(s.now, "other");     /* the user picks another network */
    s.recovery.disconnected(s.now, { 202, "home", false });
    s.run(40);
    EXPECT_EQ(s.joins, 1);
    s.recovery.disconnected(s.now, { 202, "other", false });
    s.run(5);
    EXPECT_EQ(s.joins, 2);
}

TEST(recovery_a_cancelled_join_is_no_longer_waited_for)
{
    Station s;
    s.join();
    s.recovery.join_cancelled();
    s.run(16);
    EXPECT_EQ(s.joins, 2);
}

TEST(recovery_a_join_started_during_phone_setup_goes_on_after_it)
{
    Station s;
    s.wanted = false;                            /* setup has the radio */
    s.run(5);
    s.join();
    s.run(3);
    s.wanted = true;                             /* setup is closed */
    s.run(41);
    EXPECT_EQ(s.joins, 1);
    s.run(1);
    EXPECT_EQ(s.joins, 2);
}

TEST(recovery_an_old_join_from_before_a_wifi_tool_is_not_given_up_again_after_it)
{
    Station s;
    s.join();
    s.wanted = false;
    s.run(60);
    s.wanted = true;                             /* the tool may just have joined */
    s.run(15);
    EXPECT_EQ(s.asked_to_join, 0);
}

TEST(recovery_gives_a_join_of_a_wifi_tool_time_after_the_tool_ended)
{
    Station s = connected_station();
    s.wanted = false;
    s.recovery.left(s.now);
    s.run(30);
    s.wanted = true;                             /* the tool has just called reconnect() */
    s.run(10);
    s.recovery.got_address();
    s.run(30);
    EXPECT_EQ(s.asked_to_join, 0);
}

TEST(recovery_is_not_connected_after_a_pause)
{
    Station s = connected_station();
    s.pause(60);                                 /* the driver was gone before it could report */
    s.run(16);
    EXPECT_EQ(s.asked_to_join, 1);
}

TEST(recovery_after_a_pause_the_first_join_is_not_interrupted)
{
    Station s = connected_station();
    s.pause(60);
    s.join();                                    /* the rejoin of the Wi-Fi runner */
    s.run(12);
    EXPECT_EQ(s.joins, 1);
    s.recovery.got_address();
    s.run(60);
    EXPECT_EQ(s.joins, 1);
    EXPECT_EQ(s.opened, 0);
}

#endif /* LIFECYCLE_HOST_TEST */
