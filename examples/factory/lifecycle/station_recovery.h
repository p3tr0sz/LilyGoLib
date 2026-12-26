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
 *   - The first disconnect since start-up whose reason is not ASSOC_LEAVE makes the core call
 *     begin() once by itself, whatever setAutoReconnect() says. That starts a join only if the
 *     core does not say it is connected; for AUTH_EXPIRE it goes on saying so.
 *   - Events come late, so the end of the link or join before can be reported after the next join
 *     started, and nothing in it says which one it means: the reasons are the same, also for a
 *     router that lets go with ASSOC_LEAVE. So every join has a number, and whoever starts it tells
 *     when all that was reported before it is in.
 *
 *   StationRecovery recovery;
 *   const uint32_t join = recovery.join_started(now);             // what happens
 *   recovery.earlier_results_are_in(join);  recovery.got_address();
 *   if (recovery.next_join(now) != NextJoin::Wait) join();       // what to do
 */
#pragma once

#include <stdint.h>

struct StationTimes {
    uint32_t after_loss_ms = 5000;           /* from a loss or a failed join to the next join, at least */
    uint32_t between_joins_ms = 15000;       /* from one join to the next, at least */
    uint32_t join_limit_ms = 45000;          /* a join without any result for this long is given up */
    uint32_t access_point_after_ms = 20000;  /* on no network for this long: open the access point */
    uint32_t join_first_ms = 30000;          /* but a running join gets this long before it opens */
    uint32_t asleep_after_ms = 10000;        /* not asked for this long: the watch slept */
    uint32_t earlier_results_ms = 1000;      /* they are in after this long, told or not: normally
                                              * they take milliseconds, a join seldom under a second */
};

/* What the core reports at the end of a link or a join. */
struct StationDisconnect {
    static constexpr uint8_t assoc_leave = 8;    /* reason: the watch itself left, or the router says so */

    uint8_t reason;
    bool core_says_connected;                /* it did not notice */
};

enum class NextJoin { Wait, Join, JoinAfterNoResult };
enum class AccessPoint { Closed, Open, InUse };
enum class AccessPointStep { Keep, Open, Close };

class StationRecovery {
public:
    explicit StationRecovery(const StationTimes &times = StationTimes()) : times_(times) {}

    /* What happens. */
    uint32_t join_started(uint32_t now_ms);  /* the user, a rejoin, next_join(); returns its number */
    void earlier_results_are_in(uint32_t join);  /* what is reported from now on is of this join */
    void join_refused(uint32_t now_ms);      /* it could not start, so it will have no result */
    void got_address();
    void disconnected(uint32_t now_ms, const StationDisconnect &event);
    void left(uint32_t now_ms);              /* the link is gone; a join may already be running again */
    void join_cancelled();                   /* the user left the network or switched Wi-Fi off */
    void radio_off();                        /* a pause, or nobody wants Wi-Fi: everything starts over */

    /* What to do. Every second or so one of these two: next_join() while the station is meant to
     * be on a network, leave_alone() while it is not or something else uses it. A join that is
     * running then (from phone setup, for example) still counts afterwards. */
    void leave_alone(uint32_t now_ms);
    NextJoin next_join(uint32_t now_ms);
    AccessPointStep access_point_step(uint32_t now_ms, AccessPoint access_point);

private:
    bool join_is_running(uint32_t now_ms) const;
    bool is_of_the_join_before(uint32_t now_ms);
    void run_join(uint32_t now_ms);
    void join_failed(uint32_t now_ms);
    void plan_join(uint32_t now_ms, uint32_t wait_ms);
    void forget_joins();
    void notice_sleep(uint32_t now_ms);

    StationTimes times_;
    bool connected_ = false;
    bool joining_ = false;
    uint32_t join_started_ms_ = 0;
    uint32_t join_ = 0;                      /* the number of the last join */
    bool earlier_results_due_ = false;       /* of the join or link before it */
    bool planned_ = false;                   /* the next join: this long after that moment */
    uint32_t planned_from_ms_ = 0;
    uint32_t planned_wait_ms_ = 0;
    bool off_network_ = false;               /* seen on no network by access_point_step(), since */
    uint32_t off_since_ms_ = 0;
    bool asked_ = false;                     /* anything about what to do, and when last */
    uint32_t asked_ms_ = 0;
    bool core_has_retried_ = false;          /* its one join of its own is used up */
};
