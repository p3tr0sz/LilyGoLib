#include "saved_alarms.h"

#include <algorithm>

std::optional<Alarm> SavedAlarms::read(size_t slot) const
{
    std::optional<Alarm> alarm = slot < SLOTS ? store_.alarm(slot) : std::nullopt;
    if (!alarm || !is_real(*alarm)) return std::nullopt;
    alarm->days &= 0x7F;
    return alarm;
}

bool SavedAlarms::write(size_t slot, const Alarm &alarm)
{
    if (slot >= SLOTS || !is_real(alarm)) return false;
    const std::optional<LocalSecond> now = read_time();
    counts_after_[slot] = now ? std::make_optional(minute_of(*now)) : std::nullopt;
    return store_.save_alarm(slot, alarm);
}

bool SavedAlarms::remove(size_t slot)
{
    return slot < SLOTS && store_.save_alarm(slot, std::nullopt);
}

bool SavedAlarms::is_any_on() const
{
    for (size_t slot = 0; slot < SLOTS; slot++) {
        const std::optional<Alarm> alarm = read(slot);
        if (alarm && alarm->is_on) return true;
    }
    return false;
}

/* The first look after the start, or after an alarm was written without a known time, only remembers the minute. */
void SavedAlarms::remember_look(LocalMinute now)
{
    const bool was_set_back = last_look_ && now < *last_look_;
    last_look_ = now;
    for (std::optional<LocalMinute> &counts_after : counts_after_) {
        if (!counts_after) counts_after = now;
        else if (was_set_back) counts_after = now - 1;
    }
}

std::optional<LocalSecond> SavedAlarms::read_time()
{
    const std::optional<LocalSecond> now = time_.read();
    if (now) remember_look(minute_of(*now));
    return now;
}

std::optional<LocalMinute> SavedAlarms::ring_of(size_t slot, LocalMinute now) const
{
    const std::optional<Alarm> alarm = read(slot);
    if (!alarm) return std::nullopt;
    const LocalMinute too_late = now - MOST_LATE_MIN - 1;
    return next_ring(*alarm, std::max(counts_after_[slot].value_or(now), too_late));
}

std::optional<LocalMinute> SavedAlarms::earliest_ring(LocalMinute now) const
{
    std::optional<LocalMinute> earliest;
    for (size_t slot = 0; slot < SLOTS; slot++) {
        const std::optional<LocalMinute> at = ring_of(slot, now);
        if (at && (!earliest || *at < *earliest)) earliest = at;
    }
    return earliest;
}

std::optional<RungAlarm> SavedAlarms::ring(LocalMinute at, LocalMinute now)
{
    std::optional<RungAlarm> rings;
    for (size_t slot = 0; slot < SLOTS; slot++) {
        if (ring_of(slot, now) == at) {
            Alarm alarm = *read(slot);
            if (!rings) rings = { slot, alarm.hour, alarm.minute };
            if (!alarm.days) {
                alarm.is_on = false;
                store_.save_alarm(slot, alarm);
            }
        }
        counts_after_[slot] = std::max(counts_after_[slot].value_or(at), at);
    }
    return rings;
}

std::optional<RungAlarm> SavedAlarms::take_due()
{
    if (!is_any_on()) return std::nullopt;
    const std::optional<LocalSecond> time = time_.read_if_minute_may_have_changed();
    if (!time) return std::nullopt;
    const LocalMinute now = minute_of(*time);
    remember_look(now);
    const std::optional<LocalMinute> at = earliest_ring(now);
    if (at && *at <= now) {
        time_.look_again_soon();            /* a later one may be due as well */
        return ring(*at, now);
    }
    counts_after_.fill(now);
    return std::nullopt;
}

std::optional<uint32_t> SavedAlarms::rings_in_s(size_t slot)
{
    if (slot >= SLOTS) return std::nullopt;
    const std::optional<LocalSecond> now = read_time();
    if (!now) return std::nullopt;
    const std::optional<LocalMinute> at = ring_of(slot, minute_of(*now));
    if (!at) return std::nullopt;
    return static_cast<uint32_t>(std::max<LocalSecond>(LocalSecond(*at) * 60 - *now, 0));
}

uint32_t SavedAlarms::next_wake_ms()
{
    constexpr LocalSecond SURELY_IN_THE_MINUTE_MS = 500;
    if (!is_any_on()) return 0;
    const std::optional<LocalSecond> now = read_time();
    if (!now) return 0;
    const std::optional<LocalMinute> at = earliest_ring(minute_of(*now));
    if (!at) return 0;
    if (*at <= minute_of(*now)) return 1;
    return static_cast<uint32_t>((LocalSecond(*at) * 60 - *now) * 1000 + SURELY_IN_THE_MINUTE_MS);
}

void SavedAlarms::person_set_the_time_of_day()
{
    const std::optional<LocalSecond> time = time_.read();
    if (!time) return;
    time_.look_again_soon();
    const LocalMinute now = minute_of(*time);
    if (last_look_ == now) return;
    last_look_ = now;
    counts_after_.fill(now - 1);
}
