/**
 * @file  station_recovery.h
 * @brief When the station joins its network again, and when the watch opens its own access point
 *        because it is on none. Decides only: told of what happens and asked what to do, with the
 *        time in milliseconds (any 32-bit clock, it may wrap). No Arduino, no locking.
 *
 * What it has to know about the core (Arduino 2.0.17, checked in its sources and in the driver):
 *   - WiFi.begin() always disconnects first, also in the middle of a join: the driver returns a
 *     listen interval of 3 where begin() asks for 0, so begin() takes the settings for new ones.
 *     So a running join is left alone until it has a result, or has had none for join_limit_ms.
 *   - After the first failure since start-up the core joins once more by itself.
 *
 *   StationRecovery recovery;
 *   recovery.join_started(now);  recovery.dropped(now);          // what happens
 *   if (recovery.next_join(now) != NextJoin::Wait) join();       // what to do
 */
#pragma once

#include <stdint.h>

struct StationTimes {
    uint32_t after_loss_ms = 5000;           /* from a loss or a failed join to the next join, at least */
    uint32_t between_joins_ms = 15000;       /* from one join to the next, at least */
    uint32_t join_limit_ms = 45000;          /* a join without any result for this long is given up */
    uint32_t access_point_after_ms = 20000;  /* on no network for this long: open the access point */
    uint32_t access_point_wait_ms = 10000;   /* and at most this much later, for a join to end */
    uint32_t asleep_after_ms = 10000;        /* not asked for this long: the watch slept */
};

enum class NextJoin { Wait, Join, JoinAfterNoResult };
enum class AccessPoint { Closed, Open, InUse };
enum class AccessPointStep { Keep, Open, Close };

class StationRecovery {
public:
    explicit StationRecovery(const StationTimes &times = StationTimes()) : times_(times) {}

    /* What happens. */
    void join_started(uint32_t now_ms);      /* by anyone: the user, a rejoin, next_join() */
    void join_refused(uint32_t now_ms);      /* it could not start, so it will have no result */
    void got_address();
    void dropped(uint32_t now_ms);           /* the network let go, or a join failed */
    void left(uint32_t now_ms);              /* the watch let go; a join may already be running again */
    void radio_off();                        /* a pause, or nobody wants Wi-Fi: everything starts over */

    /* What to do. Every second or so one of these two: next_join() while the station is meant to
     * be on a network, leave_alone() while it is not or something else uses it. */
    void leave_alone(uint32_t now_ms);
    NextJoin next_join(uint32_t now_ms);
    AccessPointStep access_point_step(uint32_t now_ms, AccessPoint access_point);

private:
    void plan_join(uint32_t now_ms, uint32_t wait_ms);
    void forget_joins();
    void notice_sleep(uint32_t now_ms);

    StationTimes times_;
    bool connected_ = false;
    bool joining_ = false;
    uint32_t join_started_ms_ = 0;
    bool planned_ = false;                   /* the next join: this long after that moment */
    uint32_t planned_from_ms_ = 0;
    uint32_t planned_wait_ms_ = 0;
    bool off_network_ = false;               /* seen on no network by access_point_step(), since */
    uint32_t off_since_ms_ = 0;
    bool asked_ = false;                     /* anything about what to do, and when last */
    uint32_t asked_ms_ = 0;
    bool core_has_retried_ = false;
};
