/**
 * @file  station_recovery.cpp
 * @brief When to join again and when to open the access point (station_recovery.h).
 *
 * Times are compared as unsigned differences: correct across the 49-day wrap of the clock.
 */
#include "station_recovery.h"

void StationRecovery::plan_join(uint32_t now_ms, uint32_t wait_ms)
{
    planned_ = true;
    planned_from_ms_ = now_ms;
    planned_wait_ms_ = wait_ms;
}

void StationRecovery::join_started(uint32_t now_ms)
{
    joining_ = true;
    join_started_ms_ = now_ms;
    planned_ = false;
}

void StationRecovery::join_refused(uint32_t now_ms)
{
    joining_ = false;
    plan_join(now_ms, times_.between_joins_ms);
}

void StationRecovery::got_address()
{
    connected_ = true;
    joining_ = false;
    planned_ = false;
    off_network_ = false;
}

void StationRecovery::dropped(uint32_t now_ms)
{
    connected_ = false;
    if (!core_has_retried_) {
        core_has_retried_ = true;
        join_started(now_ms);
        return;
    }
    uint32_t wait_ms = times_.after_loss_ms;
    const uint32_t join_age_ms = now_ms - join_started_ms_;
    if (joining_ && join_age_ms < times_.between_joins_ms && times_.between_joins_ms - join_age_ms > wait_ms) {
        wait_ms = times_.between_joins_ms - join_age_ms;
    }
    joining_ = false;
    plan_join(now_ms, wait_ms);
}

void StationRecovery::left(uint32_t now_ms)
{
    connected_ = false;
    if (!joining_ && !planned_) plan_join(now_ms, times_.after_loss_ms);
}

void StationRecovery::radio_off()
{
    connected_ = false;
    off_network_ = false;
    forget_joins();
}

void StationRecovery::forget_joins()
{
    joining_ = false;
    planned_ = false;
}

/* Light sleep stops Wi-Fi and the main loop. The time asleep is no time spent looking for a
 * network, so it does not count towards the access point. */
void StationRecovery::notice_sleep(uint32_t now_ms)
{
    if (asked_ && now_ms - asked_ms_ >= times_.asleep_after_ms) off_network_ = false;
    asked_ = true;
    asked_ms_ = now_ms;
}

void StationRecovery::leave_alone(uint32_t now_ms)
{
    notice_sleep(now_ms);
    forget_joins();
}

NextJoin StationRecovery::next_join(uint32_t now_ms)
{
    notice_sleep(now_ms);
    if (connected_) return NextJoin::Wait;
    if (joining_) {
        if (now_ms - join_started_ms_ < times_.join_limit_ms) return NextJoin::Wait;
        joining_ = false;
        plan_join(now_ms, times_.between_joins_ms);
        return NextJoin::JoinAfterNoResult;
    }
    if (!planned_) {
        /* Just back from a Wi-Fi tool, which may have started a join of its own. */
        plan_join(now_ms, times_.between_joins_ms);
        return NextJoin::Wait;
    }
    if (now_ms - planned_from_ms_ < planned_wait_ms_) return NextJoin::Wait;
    /* Planned again already, for when nothing can be joined: no network is saved. */
    plan_join(now_ms, times_.between_joins_ms);
    return NextJoin::Join;
}

AccessPointStep StationRecovery::access_point_step(uint32_t now_ms, AccessPoint access_point)
{
    notice_sleep(now_ms);
    if (connected_) {
        off_network_ = false;
        return access_point == AccessPoint::Open ? AccessPointStep::Close : AccessPointStep::Keep;
    }
    if (!off_network_) {
        off_network_ = true;
        off_since_ms_ = now_ms;
    }
    if (access_point != AccessPoint::Closed) return AccessPointStep::Keep;
    const uint32_t wait_ms = times_.access_point_after_ms + (joining_ ? times_.access_point_wait_ms : 0);
    return now_ms - off_since_ms_ < wait_ms ? AccessPointStep::Keep : AccessPointStep::Open;
}
