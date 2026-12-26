/**
 * @file  lifecycle_test_station_fixture.h
 * @brief A station for the host tests of station_recovery.
 *
 * Station plays the main loop: once a second it asks both questions, does what it is told and
 * counts it. Like the hardware file it joins when told to, unless no network is saved.
 */
#pragma once

#include "../lifecycle/station_recovery.h"

struct Station {
    StationRecovery recovery;
    uint32_t now;
    bool wanted = true, network_saved = true, web_desktop = true;
    AccessPoint access_point = AccessPoint::Closed;
    int joins = 0, asked_to_join = 0, given_up = 0, opened = 0, closed = 0;
    uint32_t last_join = 0, opened_at = 0;

    /* The core's own second join after the first failure is behind it, except in its own tests. */
    explicit Station(uint32_t start = 100000) : now(start)
    {
        lose();
        recovery.radio_off();
    }

    /* The network let go, or the running join failed. */
    void lose() { recovery.disconnected(now, { 200, false }); }

    void join()
    {
        joins++;
        last_join = now;
        recovery.earlier_results_are_in(recovery.join_started(now));
    }

    void ask_for_a_join()
    {
        if (!wanted) return recovery.leave_alone(now);
        const NextJoin next = recovery.next_join(now);
        if (next == NextJoin::Wait) return;
        asked_to_join++;
        if (next == NextJoin::JoinAfterNoResult) given_up++;
        if (network_saved) join();
    }

    void ask_for_the_access_point()
    {
        const AccessPointStep step = recovery.access_point_step(now, access_point);
        if (step == AccessPointStep::Open) {
            opened++;
            opened_at = now;
            access_point = AccessPoint::Open;
        } else if (step == AccessPointStep::Close) {
            closed++;
            access_point = AccessPoint::Closed;
        }
    }

    void run(int seconds)
    {
        for (int i = 0; i < seconds; i++) {
            now += 1000;
            if (web_desktop) ask_for_the_access_point();
            ask_for_a_join();
        }
    }

    /* Bluetooth takes the radio: the access point goes, nothing is asked for it meanwhile. */
    void pause(int seconds)
    {
        access_point = AccessPoint::Closed;
        recovery.radio_off();
        wanted = false;
        for (int i = 0; i < seconds; i++) {
            now += 1000;
            ask_for_a_join();
        }
        wanted = true;
    }

    /* Joins that find nothing: every one fails three seconds after it started. */
    void run_without_a_network(int seconds)
    {
        int failed = joins - 1;
        for (int i = 0; i < seconds; i++) {
            run(1);
            if (joins > failed && now - last_join == 3000) {
                lose();
                failed = joins;
            }
        }
    }
};

inline Station connected_station(uint32_t start = 100000)
{
    Station s(start);
    s.join();
    s.recovery.got_address();
    s.run(1);
    s.joins = 0;
    return s;
}
