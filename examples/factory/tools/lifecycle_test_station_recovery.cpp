#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  lifecycle_test_station_recovery.cpp
 * @brief Host tests for station_recovery: when the station joins its network again.
 */
#include "host_test.h"
#include "lifecycle_test_station_fixture.h"

#include <initializer_list>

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
    fresh.join_started(1000);
    fresh.disconnected(4000, { 200, false });                         /* the core joins again here, once */
    for (uint32_t t = 5000; t < 49000; t += 1000) EXPECT_TRUE(fresh.next_join(t) == NextJoin::Wait);
    fresh.disconnected(49000, { 200, false });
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
    fresh.join_started(1000);
    fresh.got_address();
    fresh.disconnected(50000, { 2, true });              /* the core's own join does nothing then */
    EXPECT_TRUE(fresh.next_join(54999) == NextJoin::Wait);
    EXPECT_TRUE(fresh.next_join(55000) == NextJoin::Join);
    fresh.join_started(55000);
    fresh.disconnected(58000, { 200, false });                        /* and there will not be another one */
    EXPECT_TRUE(fresh.next_join(70000) == NextJoin::Join);
}

TEST(recovery_a_join_the_router_ends_with_reason_8_is_over)
{
    Station s = connected_station();
    s.lose();
    s.run(8);                                    /* the join began after 5 s */
    s.recovery.disconnected(s.now, { StationDisconnect::assoc_leave, false });
    s.run(11);
    EXPECT_EQ(s.joins, 1);
    s.run(1);
    EXPECT_EQ(s.joins, 2);
}

TEST(recovery_leaving_a_network_does_not_use_up_the_cores_own_join)
{
    StationRecovery fresh;
    fresh.earlier_results_are_in(fresh.join_started(1000));
    fresh.got_address();
    fresh.disconnected(5000, { StationDisconnect::assoc_leave, false });
    fresh.earlier_results_are_in(fresh.join_started(10000));
    fresh.disconnected(13000, { 200, false });   /* the core joins again here */
    for (uint32_t t = 14000; t < 58000; t += 1000) EXPECT_TRUE(fresh.next_join(t) == NextJoin::Wait);
}

/* ---------------------------------------------------------------- results of the join before */

TEST(recovery_a_late_result_of_the_join_before_does_not_end_the_new_one)
{
    for (uint8_t reason : { uint8_t(202), StationDisconnect::assoc_leave }) {
        Station s;
        s.join();
        s.run(9);
        const uint32_t join = s.recovery.join_started(s.now);     /* the user picks a network */
        s.recovery.disconnected(s.now, { reason, false });
        s.recovery.earlier_results_are_in(join);
        s.run(40);
        EXPECT_EQ(s.joins, 1);
        s.recovery.disconnected(s.now, { reason, false });
        s.run(5);
        EXPECT_EQ(s.joins, 2);
    }
}

TEST(recovery_a_failure_right_after_the_mark_is_of_the_new_join)
{
    Station s;
    s.join();
    s.lose();
    s.run(15);
    EXPECT_EQ(s.joins, 2);
}

TEST(recovery_two_joins_in_a_row_do_not_mix_their_marks)
{
    Station s;
    const uint32_t first = s.recovery.join_started(s.now);
    const uint32_t second = s.recovery.join_started(s.now);
    s.recovery.earlier_results_are_in(first);
    s.lose();                                    /* the end of the first */
    s.recovery.earlier_results_are_in(second);
    s.run(44);
    EXPECT_EQ(s.joins, 0);
    s.lose();
    s.run(5);
    EXPECT_EQ(s.joins, 1);
}

/* A join without a mark that fails after so long: when is the next one? */
static uint32_t next_join_after_a_failure_without_a_mark(uint32_t start, uint32_t failed_after_ms)
{
    StationRecovery recovery;
    recovery.disconnected(start, { 200, false });                 /* the core's own join is used up */
    recovery.join_started(start);
    recovery.disconnected(start + failed_after_ms, { 201, false });
    uint32_t after = 2000;
    while (recovery.next_join(start + after) == NextJoin::Wait) after += 1000;
    return after;
}

TEST(recovery_a_lost_mark_is_waited_for_a_second)
{
    EXPECT_EQ(next_join_after_a_failure_without_a_mark(100000, 999), 45000u);
    EXPECT_EQ(next_join_after_a_failure_without_a_mark(100000, 1000), 15000u);
    EXPECT_EQ(next_join_after_a_failure_without_a_mark(100000, 1001), 15000u);
}

TEST(recovery_a_lost_mark_is_waited_for_a_second_across_the_clock_wrap)
{
    for (uint32_t before = 1; before < 1200; before += 100) {
        EXPECT_EQ(next_join_after_a_failure_without_a_mark(0u - before, 500), 45000u);
        EXPECT_EQ(next_join_after_a_failure_without_a_mark(0u - before, 999), 45000u);
        EXPECT_EQ(next_join_after_a_failure_without_a_mark(0u - before, 1000), 15000u);
    }
}

TEST(recovery_a_mark_that_arrives_after_a_pause_changes_nothing)
{
    Station s = connected_station();
    const uint32_t before = s.recovery.join_started(s.now);
    s.pause(5);
    const uint32_t after = s.recovery.join_started(s.now);
    s.recovery.earlier_results_are_in(before);
    s.lose();                                    /* the radio going off, reported late */
    s.recovery.earlier_results_are_in(after);
    s.run(44);
    EXPECT_EQ(s.joins, 0);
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
