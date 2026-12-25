#if defined(WIFI_STATION_HOST_TEST)
/**
 * @file  wifi_station_host_test.cpp
 * @brief The watch's own wifi_resource_esp.cpp on a fake core and driver (fake_wifi.cpp): that it
 *        passes the right events on and joins in the right order. When to join is tested in
 *        lifecycle_test_station_recovery.cpp.
 *
 * Every test runs in a process of its own, because the firmware file starts up only once.
 */
#include "../host_test.h"
#include "WiFi.h"
#include "firmware_stubs.h"
#include "lifecycle/lifecycle_log.h"
#include "lifecycle/resources/wifi_resource.h"
#include "lifecycle/resources/wifi_runner.h"
#include "lifecycle/resources/wifi_station.h"

#include <sys/wait.h>
#include <unistd.h>

/* ---------------------------------------------------------------- the firmware around it */

static bool s_wanted = false, s_phone_setup = false;
static AccessPoint s_access_point = AccessPoint::Closed;
static int s_access_point_opened = 0;

static int s_log_lines = 0;
void lifecycle_log(const char *) { s_log_lines++; }
bool wifi_switch_is_on(void) { return true; }
bool hw_wifi_station_wanted(void) { return s_wanted; }
bool web_server_link_up(void) { return true; }
void web_server_link_down(void) { s_access_point = AccessPoint::Closed; }
bool web_provision_busy(void) { return s_phone_setup; }
const char *tools_wifi_owner(void) { return ""; }

static bool notice_up(const app_resource_t *, resource_error_t *) { return true; }
static void notice_down(const app_resource_t *) {}
const app_resource_t wifi_pause_notice = { "notice", notice_up, notice_down, NULL };

static void join(const char *ssid)
{
    s_wanted = true;
    wifi_station_join(ssid, "a password");
}
void hw_wifi_autoconnect(void) { join("home"); }

/* ---------------------------------------------------------------- time */

static void ask_for_the_access_point()
{
    if (s_phone_setup || !resource_gate_running(&wifi_gate)) return;
    const AccessPointStep step = wifi_station_access_point_step(s_access_point);
    if (step == AccessPointStep::Open) {
        s_access_point = AccessPoint::Open;
        s_access_point_opened++;
    }
    if (step == AccessPointStep::Close) s_access_point = AccessPoint::Closed;
}

static void run(int seconds)
{
    for (int i = 0; i < seconds * 4; i++) {
        fake_time_passes(250);
        if (i % 4 == 0) ask_for_the_access_point();
        wifi_station_keep(millis());
    }
}

static int seconds_until_joined()
{
    int seconds = 0;
    while (fake_network_joined().empty() && seconds < 300) {
        run(1);
        seconds++;
    }
    return seconds;
}

/* On the network "home", which takes three seconds to join. */
static void start_up()
{
    fake_network("home", { true, 1500, 3000 });
    resource_error_t error;
    resource_gate_want(&wifi_gate, &error);
    run(10);
    EXPECT_TRUE(fake_network_joined() == "home");
}

/* The same, with the core's own second join used up. */
static void start_up_after_a_loss()
{
    start_up();
    fake_loss(WIFI_REASON_BEACON_TIMEOUT);
    run(10);
    EXPECT_TRUE(fake_network_joined() == "home");
    fake_radio = FakeRadio();
}

/* ---------------------------------------------------------------- a loss */

TEST(station_rejoins_soon_after_the_first_loss_the_core_does_not_notice)
{
    start_up();
    fake_loss(WIFI_REASON_AUTH_EXPIRE);
    EXPECT_FALSE(WiFi.isConnected());
    EXPECT_TRUE(seconds_until_joined() <= 10);
    EXPECT_EQ(s_access_point_opened, 0);
}

TEST(station_rejoins_soon_after_a_wake_that_shows_such_a_loss)
{
    start_up();
    fake_time_passes(10 * 60000);
    run(1);
    fake_loss(WIFI_REASON_AUTH_EXPIRE);
    EXPECT_TRUE(seconds_until_joined() <= 10);
    EXPECT_EQ(s_access_point_opened, 0);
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

TEST(station_lets_a_slow_join_finish)
{
    start_up_after_a_loss();
    fake_network("home", { true, 1500, 25000 });
    fake_loss(WIFI_REASON_BEACON_TIMEOUT);
    EXPECT_TRUE(seconds_until_joined() <= 32);
    EXPECT_EQ(fake_radio.joins, 1);
}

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

TEST(station_is_not_misled_by_a_late_event_of_the_network_before)
{
    start_up_after_a_loss();
    fake_radio.events_late = true;
    fake_network("home", { true, 1500, 30000 });
    fake_network("other", { true, 1500, 25000 });
    fake_loss(WIFI_REASON_BEACON_TIMEOUT);
    run(9);
    join("other");
    run(26);
    EXPECT_TRUE(fake_network_joined() == "other");
}

TEST(station_keeps_the_join_of_a_phone_setup_that_was_closed)
{
    start_up_after_a_loss();
    fake_network("home", { false, 2500, 0 });
    fake_network("other", { true, 1500, 25000 });
    fake_loss(WIFI_REASON_BEACON_TIMEOUT);
    run(20);
    s_phone_setup = true;
    run(20);
    join("other");
    run(3);
    s_phone_setup = false;
    run(24);
    EXPECT_TRUE(fake_network_joined() == "other");
    EXPECT_EQ(s_access_point_opened, 0);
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
    EXPECT_EQ(s_access_point_opened, 0);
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
    EXPECT_EQ(s_access_point_opened, 0);
    run(12);
    EXPECT_EQ(s_access_point_opened, 1);
}

TEST(station_away_from_home_logs_a_few_lines)
{
    start_up_after_a_loss();
    fake_network("home", { false, 2500, 0 });
    s_log_lines = 0;
    fake_loss(WIFI_REASON_BEACON_TIMEOUT);
    run(3600);
    EXPECT_TRUE(s_log_lines <= 5);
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
    s_wanted = false;
    wifi_station_leave();
    run(60);
    EXPECT_TRUE(fake_network_joined().empty());
    EXPECT_EQ(fake_radio.joins, 0);
}

/* ---------------------------------------------------------------- one process per test */

static bool passes(const host_test_case &test)
{
    fflush(stdout);
    const pid_t child = fork();
    if (child == 0) {
        host_test_current() = test.name;
        test.fn();
        fflush(stdout);
        _exit(host_test_exit_code());
    }
    int status = 0;
    return child > 0 && waitpid(child, &status, 0) == child && WIFEXITED(status) && WEXITSTATUS(status) == 0;
}

int main()
{
    int tests = 0, failed = 0;
    for (const host_test_case *test = host_test_first(); test; test = test->next) {
        const bool ok = passes(*test);
        tests++;
        if (!ok) failed++;
        printf("  %s %s\n", ok ? "ok  " : "FAIL", test->name);
    }
    printf("\n%d tests, %d failed\n", tests, failed);
    return failed ? 1 : 0;
}
#endif /* WIFI_STATION_HOST_TEST */
