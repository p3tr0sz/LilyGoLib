#if defined(WIFI_STATION_HOST_TEST)
/**
 * @file  wifi_station_networks_test.cpp
 * @brief The watch's own wifi_resource_esp.cpp when another network is chosen: that a join is not
 *        blamed for the one before, and that a network that cannot be joined is a failed join.
 */
#include "station_fixture.h"

#include <string>

/* ---------------------------------------------------------------- another network */

static void change_networks_during_a_join(const char *next)
{
    start_up_after_a_loss();
    fake_network("home", { true, 1500, 30000 });
    fake_network("other", { true, 1500, 25000 });
    fake_loss(WIFI_REASON_BEACON_TIMEOUT);
    run(9);                                      /* "home" is authenticating */
    join(next);
    EXPECT_EQ(fake_radio.joins_cut_off, 1);
    run(31);
    EXPECT_TRUE(fake_network_joined() == next);
    EXPECT_EQ(fake_radio.joins_cut_off, 1);
}

TEST(station_stays_with_the_network_chosen_during_a_join) { change_networks_during_a_join("other"); }
TEST(station_can_start_the_same_join_again) { change_networks_during_a_join("home"); }

/* The event about the cut off join is still on its way when the new one starts. */
static void change_networks_with_late_events(const char *next)
{
    start_up_after_a_loss();
    fake_radio.events_late = true;
    fake_network("home", { true, 1500, 30000 });
    fake_network("other", { true, 1500, 25000 });
    fake_loss(WIFI_REASON_BEACON_TIMEOUT);
    run(9);
    join(next);
    run(31);
    EXPECT_TRUE(fake_network_joined() == next);
    EXPECT_EQ(fake_radio.joins, 2);
}

TEST(station_is_not_misled_by_a_late_event_of_the_network_before) { change_networks_with_late_events("other"); }
TEST(station_is_not_misled_by_a_late_event_of_the_same_network) { change_networks_with_late_events("home"); }

TEST(station_joins_the_last_of_two_networks_chosen_at_once)
{
    start_up_after_a_loss();
    fake_radio.events_late = true;
    fake_network("other", { true, 1500, 25000 });
    fake_network("third", { true, 1500, 25000 });
    join("other");                               /* leaves "home" */
    join("third");
    run(26);
    EXPECT_TRUE(fake_network_joined() == "third");
    EXPECT_EQ(fake_radio.joins, 2);
}

/* The mark is in long before, so the failure counts: the next join is 15 s after the first. */
static int joins_after_failures_within_a_second(bool marks_refused)
{
    start_up_after_a_loss();
    fake_radio.marks_refused = marks_refused;
    fake_network("home", { false, 500, 0 });
    fake_loss(WIFI_REASON_BEACON_TIMEOUT);
    run(5 + 15 + 1);
    return fake_radio.joins;
}

TEST(station_sees_that_a_join_failed_at_once) { EXPECT_EQ(joins_after_failures_within_a_second(false), 2); }
TEST(station_does_without_the_mark_when_the_queue_is_full) { EXPECT_EQ(joins_after_failures_within_a_second(true), 2); }

TEST(station_does_not_wait_long_for_a_mark_that_was_lost)
{
    start_up_after_a_loss();
    fake_radio.marks_lost = true;
    fake_network("home", { false, 2500, 0 });
    fake_loss(WIFI_REASON_BEACON_TIMEOUT);
    run(5 + 15 + 1);
    EXPECT_EQ(fake_radio.joins, 2);
}

TEST(station_rejoins_after_wifi_was_paused_before_the_mark_arrived)
{
    start_up_after_a_loss();
    resource_error_t error;
    fake_radio.events_held = true;
    join("home");
    EXPECT_TRUE(resource_gate_hush(&wifi_gate, "Bluetooth", &error));
    fake_radio.events_held = false;
    run(5);
    resource_gate_unhush(&wifi_gate, "Bluetooth");
    EXPECT_TRUE(seconds_until_joined() <= 5);
}

/* ---------------------------------------------------------------- what the core does not take */

static const std::string LONGEST_NAME(32, 'n'), LONGEST_PASSWORD(64, 'p');

static void join_fails_for(const std::string &ssid, const std::string &password)
{
    start_up_after_a_loss();
    fake_network(LONGEST_NAME.c_str(), { true, 1500, 3000 });
    fake_radio.events_late = true;
    firmware.phone_setup = true;                        /* nothing else joins meanwhile */
    join(ssid.c_str(), password.c_str());
    EXPECT_TRUE(WiFi.status() == WL_CONNECT_FAILED);
    run(30);
    EXPECT_FALSE(WiFi.isConnected());
    EXPECT_TRUE(fake_network_joined().empty());
    firmware.phone_setup = false;
    EXPECT_TRUE(seconds_until_joined() <= 20);
    EXPECT_TRUE(fake_network_joined() == "home");
}

TEST(station_an_empty_name_is_a_failed_join) { join_fails_for("", ""); }
TEST(station_a_name_too_long_is_a_failed_join) { join_fails_for(LONGEST_NAME + "n", ""); }
TEST(station_a_password_too_long_is_a_failed_join) { join_fails_for(LONGEST_NAME, LONGEST_PASSWORD + "p"); }

TEST(station_joins_with_the_longest_name_and_password)
{
    start_up_after_a_loss();
    fake_network(LONGEST_NAME.c_str(), { true, 1500, 3000 });
    join(LONGEST_NAME.c_str(), LONGEST_PASSWORD.c_str());
    run(5);
    EXPECT_TRUE(fake_network_joined() == LONGEST_NAME);
}

TEST(station_is_not_connected_to_the_network_before_while_it_joins)
{
    start_up_after_a_loss();
    fake_radio.events_late = true;
    join("other");
    EXPECT_FALSE(WiFi.isConnected());
}

TEST(station_keeps_the_join_of_a_phone_setup_that_was_closed)
{
    start_up_after_a_loss();
    fake_network("home", { false, 2500, 0 });
    fake_network("other", { true, 1500, 25000 });
    fake_loss(WIFI_REASON_BEACON_TIMEOUT);
    run(20);
    firmware.phone_setup = true;
    run(20);
    join("other");
    run(3);
    firmware.phone_setup = false;
    run(24);
    EXPECT_TRUE(fake_network_joined() == "other");
    EXPECT_EQ(firmware.access_point_opened, 0);
}
#endif /* WIFI_STATION_HOST_TEST */
