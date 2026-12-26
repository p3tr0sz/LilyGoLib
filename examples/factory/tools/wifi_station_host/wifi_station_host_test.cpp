#if defined(WIFI_STATION_HOST_TEST)
/**
 * @file  wifi_station_host_test.cpp
 * @brief The watch's own wifi_resource_esp.cpp on a fake core and driver (fake_wifi.cpp): that it
 *        passes the right events on, and joins only when it may. When to join is tested in
 *        lifecycle_test_station_recovery.cpp.
 */
#include "station_fixture.h"
#include "lifecycle/resources/web_link_gate.h"

/* ---------------------------------------------------------------- a loss */

TEST(station_rejoins_soon_after_the_first_loss_the_core_does_not_notice)
{
    start_up();
    fake_loss(WIFI_REASON_AUTH_EXPIRE);
    EXPECT_FALSE(WiFi.isConnected());
    EXPECT_TRUE(seconds_until_joined() <= 10);
    EXPECT_EQ(firmware.access_point_opened, 0);
}

TEST(station_rejoins_soon_after_a_wake_that_shows_such_a_loss)
{
    start_up();
    fake_time_passes(10 * 60000);
    run(1);
    fake_loss(WIFI_REASON_AUTH_EXPIRE);
    EXPECT_TRUE(seconds_until_joined() <= 10);
    EXPECT_EQ(firmware.access_point_opened, 0);
}

TEST(station_does_not_cut_off_the_cores_own_join)
{
    start_up();
    fake_radio = FakeRadio();
    fake_network("home", { true, 1500, 12000 });
    fake_loss(WIFI_REASON_BEACON_TIMEOUT);
    EXPECT_TRUE(seconds_until_joined() <= 13);
    EXPECT_EQ(fake_radio.joins_cut_off, 0);
}

TEST(station_rejoins_soon_after_every_later_loss)
{
    start_up_after_a_loss();
    for (uint8_t reason : { WIFI_REASON_AUTH_EXPIRE, WIFI_REASON_BEACON_TIMEOUT, WIFI_REASON_ASSOC_LEAVE }) {
        fake_loss(reason);
        EXPECT_TRUE(seconds_until_joined() <= 10);
        run(5);
    }
    EXPECT_EQ(fake_radio.joins_cut_off, 0);
}

TEST(station_rejoins_soon_when_the_router_ends_a_join_with_reason_8)
{
    start_up_after_a_loss();
    fake_network("home", { true, 1500, 6000 });
    fake_loss(WIFI_REASON_BEACON_TIMEOUT);
    run(8);                                      /* the join that began after 5 s is authenticating */
    fake_loss(WIFI_REASON_ASSOC_LEAVE);
    EXPECT_TRUE(seconds_until_joined() <= 25);
}

TEST(station_rejoins_after_it_lost_its_address)
{
    start_up_after_a_loss();
    fake_address_lost();
    run(10);
    EXPECT_EQ(fake_radio.joins, 1);
    EXPECT_TRUE(WiFi.isConnected());
}

TEST(station_rejoins_after_something_stopped_the_radio)
{
    start_up_after_a_loss();
    fake_radio_stops();
    EXPECT_TRUE(seconds_until_joined() <= 10);
}

TEST(station_lets_a_slow_join_finish)
{
    start_up_after_a_loss();
    fake_network("home", { true, 1500, 25000 });
    fake_loss(WIFI_REASON_BEACON_TIMEOUT);
    EXPECT_TRUE(seconds_until_joined() <= 32);
    EXPECT_EQ(fake_radio.joins, 1);
}

/* ---------------------------------------------------------------- the radio */

static void bluetooth_opens()
{
    resource_error_t error;
    EXPECT_TRUE(resource_gate_hush(&wifi_gate, "Bluetooth", &error));
}

static void bluetooth_closes() { resource_gate_unhush(&wifi_gate, "Bluetooth"); }

TEST(station_rejoins_after_a_pause_without_opening_the_access_point)
{
    start_up_after_a_loss();
    fake_network("home", { true, 1500, 12000 });
    bluetooth_opens();
    run(60);
    EXPECT_TRUE(fake_network_joined().empty());
    bluetooth_closes();
    EXPECT_TRUE(seconds_until_joined() <= 13);
    EXPECT_EQ(fake_radio.joins, 1);
    EXPECT_EQ(firmware.access_point_opened, 0);
}

TEST(station_a_pause_starts_the_access_point_time_again)
{
    start_up_after_a_loss();
    fake_network("home", { false, 2500, 0 });
    fake_loss(WIFI_REASON_BEACON_TIMEOUT);
    run(15);
    bluetooth_opens();
    run(8);
    bluetooth_closes();
    run(18);
    EXPECT_EQ(firmware.access_point_opened, 0);
    run(12);
    EXPECT_EQ(firmware.access_point_opened, 1);
}

TEST(station_away_from_home_logs_a_few_lines)
{
    start_up_after_a_loss();
    fake_network("home", { false, 2500, 0 });
    firmware.log_lines = 0;
    fake_loss(WIFI_REASON_BEACON_TIMEOUT);
    run(3600);
    EXPECT_TRUE(firmware.log_lines <= 5);
}

TEST(station_tries_again_when_the_radio_did_not_start)
{
    start_up_after_a_loss();
    bluetooth_opens();
    run(5);
    fake_radio.starts = false;
    bluetooth_closes();
    run(5);
    fake_radio.starts = true;
    EXPECT_TRUE(seconds_until_joined() <= 15);
}

TEST(station_leaves_when_told_and_does_not_come_back)
{
    start_up_after_a_loss();
    firmware.wanted = false;
    wifi_station_leave();
    run(60);
    EXPECT_TRUE(fake_network_joined().empty());
    EXPECT_EQ(fake_radio.joins, 0);
}

TEST(station_a_cancelled_join_does_not_hold_back_the_access_point)
{
    start_up_after_a_loss();
    fake_loss(WIFI_REASON_BEACON_TIMEOUT);
    run(6);                                      /* one second into a join, which is not reported */
    firmware.wanted = false;
    wifi_station_leave();
    run(17);
    EXPECT_EQ(firmware.access_point_opened, 1);
}

/* ---------------------------------------------------------------- whose radio it is */

static int joins_in_a_minute_after_a_loss()
{
    fake_loss(WIFI_REASON_BEACON_TIMEOUT);
    run(60);
    return fake_radio.joins;
}

TEST(station_does_not_join_while_wifi_is_switched_off)
{
    start_up_after_a_loss();
    firmware.switched_on = false;
    EXPECT_EQ(joins_in_a_minute_after_a_loss(), 0);
}

TEST(station_does_not_join_during_phone_setup)
{
    start_up_after_a_loss();
    firmware.phone_setup = true;
    EXPECT_EQ(joins_in_a_minute_after_a_loss(), 0);
}

TEST(station_does_not_join_while_a_wifi_tool_has_the_radio)
{
    start_up_after_a_loss();
    firmware.tool = "sniffer";
    EXPECT_EQ(joins_in_a_minute_after_a_loss(), 0);
    firmware.tool = "";
    EXPECT_TRUE(seconds_until_joined() <= 20);
}

TEST(station_does_not_rejoin_after_a_pause_with_wifi_switched_off)
{
    start_up_after_a_loss();
    bluetooth_opens();
    firmware.switched_on = false;
    bluetooth_closes();
    run(60);
    EXPECT_EQ(fake_radio.joins, 0);
}

/* ---------------------------------------------------------------- the web desktop's link, before and after a pause */

static bool link_drops(resource_error_t *error = nullptr) { return web_link_dropped.acquire(&web_link_dropped, error); }
static void link_is_released() { web_link_dropped.release(&web_link_dropped); }

/* In the order of announced_pause.h. */
TEST(web_desktop_answers_no_requests_until_the_pause_is_over)
{
    start_up();
    EXPECT_TRUE(link_drops());
    EXPECT_FALSE(firmware.answers_requests);
    bluetooth_opens();
    run(10);
    EXPECT_FALSE(firmware.answers_requests);
    bluetooth_closes();
    link_is_released();
    EXPECT_TRUE(firmware.answers_requests);
}

TEST(web_desktop_in_an_update_refuses_the_pause_and_says_why)
{
    start_up();
    firmware.is_in_an_update = true;
    resource_error_t error;
    EXPECT_FALSE(link_drops(&error));
    EXPECT_STREQ(error.message, "An update is being installed.");
    EXPECT_TRUE(firmware.answers_requests);
}

TEST(web_desktop_whose_server_does_not_stop_refuses_the_pause_and_says_why)
{
    start_up();
    firmware.server_stops = false;
    resource_error_t error;
    EXPECT_FALSE(link_drops(&error));
    EXPECT_STREQ(error.message, "The web desktop does not stop.");
    EXPECT_TRUE(firmware.answers_requests);
    EXPECT_TRUE(resource_gate_running(&web_link_gate));
}

TEST(web_desktop_is_back_after_a_pause_that_was_refused_once_its_server_had_stopped)
{
    start_up();
    EXPECT_TRUE(link_drops());
    link_is_released();
    EXPECT_TRUE(firmware.answers_requests);
    EXPECT_TRUE(resource_gate_running(&web_link_gate));
}

TEST(web_desktop_that_does_not_start_after_a_refused_pause_is_tried_again)
{
    start_up();
    EXPECT_TRUE(link_drops());
    firmware.server_starts = false;
    link_is_released();
    EXPECT_FALSE(resource_gate_running(&web_link_gate));
    EXPECT_FALSE(resource_gate_hushed_by(&web_link_gate) != nullptr);
    firmware.server_starts = true;
    wifi_retry(millis());
    fake_time_passes(6000);
    wifi_retry(millis());
    EXPECT_TRUE(firmware.answers_requests);
}

TEST(web_desktop_that_is_off_the_network_already_refuses_nothing_and_stays_off)
{
    start_up();
    bluetooth_opens();
    firmware.server_stops = false;
    EXPECT_TRUE(link_drops());
    link_is_released();
    EXPECT_FALSE(firmware.answers_requests);
}
#endif /* WIFI_STATION_HOST_TEST */
