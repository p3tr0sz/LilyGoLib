#if defined(WIFI_STATION_HOST_TEST)
/**
 * @file  station_fixture.cpp
 * @brief The firmware around the station file, and the runner of its tests (station_fixture.h).
 */
#include "station_fixture.h"
#include "core/lifecycle/lifecycle_log.h"

#include <sys/wait.h>
#include <unistd.h>

/* ---------------------------------------------------------------- the firmware around it */

FakeFirmware firmware;

void lifecycle_log(const char *) { firmware.log_lines++; }
bool wifi_switch_is_on(void) { return firmware.switched_on; }
bool hw_wifi_station_wanted(void) { return firmware.wanted; }
bool web_server_link_up(void)
{
    if (firmware.server_starts) firmware.answers_requests = true;
    return firmware.answers_requests;
}
void web_server_link_down(void)
{
    firmware.answers_requests = false;
    firmware.access_point = AccessPoint::Closed;
}
bool web_requests_may_end(resource_error_t *error)
{
    if (firmware.is_in_an_update) resource_error_set(error, "An update is being installed.");
    return !firmware.is_in_an_update;
}
bool web_server_try_link_down(resource_error_t *error)
{
    if (!web_requests_may_end(error)) return false;
    if (firmware.server_stops) web_server_link_down();
    else resource_error_set(error, "The web desktop does not stop.");
    return firmware.server_stops;
}
bool web_provision_busy(void) { return firmware.phone_setup; }
const char *tools_wifi_owner(void) { return firmware.tool; }

void join(const char *ssid, const char *password)
{
    firmware.wanted = true;
    wifi_station_join(ssid, password);
}
void hw_wifi_autoconnect(void) { join("home"); }

/* ---------------------------------------------------------------- time */

static void ask_for_the_access_point()
{
    if (firmware.phone_setup || !resource_gate_running(&wifi_gate)) return;
    const AccessPointStep step = wifi_station_access_point_step(firmware.access_point);
    if (step == AccessPointStep::Open) {
        firmware.access_point = AccessPoint::Open;
        firmware.access_point_opened++;
    }
    if (step == AccessPointStep::Close) firmware.access_point = AccessPoint::Closed;
}

void run(int seconds)
{
    for (int i = 0; i < seconds * 4; i++) {
        fake_time_passes(250);
        if (i % 4 == 0) ask_for_the_access_point();
        wifi_station_keep(millis());
    }
}

int seconds_until_joined()
{
    int seconds = 0;
    while (fake_network_joined().empty() && seconds < 300) {
        run(1);
        seconds++;
    }
    return seconds;
}

void start_up()
{
    fake_network("home", { true, 1500, 3000 });
    resource_error_t error;
    resource_gate_want(&wifi_gate, &error);
    run(10);
    EXPECT_TRUE(fake_network_joined() == "home");
}

void start_up_after_a_loss()
{
    start_up();
    fake_loss(WIFI_REASON_BEACON_TIMEOUT);
    run(10);
    EXPECT_TRUE(fake_network_joined() == "home");
    fake_radio = FakeRadio();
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
