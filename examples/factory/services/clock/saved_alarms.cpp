#include "saved_alarms.h"

#include "saved_minute.h"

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
    if (now && last_ring_[slot] && minute_of(*now) < last_ring_[slot]->minute) last_ring_[slot].reset();
    settled_until_[slot].reset();
    return store_.save_alarm(slot, alarm, now && is_known(minute_of(*now)) ? counts_after_[slot] : std::nullopt);
}

bool SavedAlarms::remove(size_t slot)
{
    return slot < SLOTS && store_.save_alarm(slot, std::nullopt, std::nullopt);
}

bool SavedAlarms::is_any_on() const
{
    for (size_t slot = 0; slot < SLOTS; slot++) {
        const std::optional<Alarm> alarm = read(slot);
        if (alarm && alarm->is_on) return true;
    }
    return false;
}

void SavedAlarms::save_if_it_matters(size_t slot)
{
    const std::optional<Alarm> alarm = read(slot);
    const std::optional<LocalMinute> now = counts_after_[slot], saved = store_.counts_after(slot);
    if (!alarm || !alarm->is_on || !now || !is_known(*now)) return;
    if (saved && is_known(*saved) && next_ring(*alarm, *saved) == next_ring(*alarm, *now)) return;
    store_.save_alarm(slot, alarm, now);
}

void SavedAlarms::remember_look(LocalSecond second)
{
    const LocalMinute now = minute_of(second);
    const bool was_known = last_look_ && is_known(*last_look_), was_set_back = last_look_ && now < *last_look_;
    last_look_ = now;
    if (is_known(now) && !was_known) clock_became_known(now);
    else if (was_set_back) clock_went_back(second);
    for (std::optional<LocalMinute> &counts_after : counts_after_) counts_after = counts_after.value_or(now);
}

/* At the first look, or when Network Time set a clock that ran from 2000 on. Without a minute in the file the first look
 * only remembers the minute, and a clock that was set rings up to ten minutes late, but tells nothing of what is older. */
void SavedAlarms::clock_became_known(LocalMinute now)
{
    known_since_ = now;
    for (size_t slot = 0; slot < SLOTS; slot++) {
        settled_until_[slot] = store_.counts_after(slot);
        if (still_counts(settled_until_[slot], now)) counts_after_[slot] = settled_until_[slot];
        else counts_after_[slot] = counts_after_[slot] ? now - MOST_LATE_MIN - 1 : now;
        save_if_it_matters(slot);
    }
}

/* To a time before the first look: then it was wrong since the start, and what happened before counts again. */
void SavedAlarms::clock_went_back(LocalSecond second)
{
    const LocalMinute now = minute_of(second);
    const bool was_never_right = is_known(now) && now < known_since_;
    missed_.clock_went_back(now);
    for (size_t slot = 0; slot < SLOTS; slot++) {
        LocalMinute counts_after = now - 1;
        if (was_never_right && still_counts(settled_until_[slot], now)) counts_after = *settled_until_[slot];
        if (last_ring_[slot]) counts_after = after_repeated_ring(*last_ring_[slot], std::min(counts_after, now), second);
        counts_after_[slot] = counts_after;
        if (!missed_.is_to_tell(slot)) save_if_it_matters(slot);
    }
    known_since_ = was_never_right ? now : std::min(known_since_, now - 1);
}

std::optional<LocalSecond> SavedAlarms::read_time()
{
    const std::optional<LocalSecond> now = time_.read();
    if (now) remember_look(*now);
    return now;
}

std::optional<LocalMinute> SavedAlarms::ring_of(size_t slot, LocalMinute now) const
{
    const std::optional<Alarm> alarm = read(slot);
    if (!alarm) return std::nullopt;
    return next_ring(*alarm, std::max(counts_after_[slot].value_or(now), now - MOST_LATE_MIN - 1));
}

/* Asked for the moment when the minute of the last ring comes again, or came: if that is too soon after the ring began, the
 * alarm counts only from then on. */
LocalMinute SavedAlarms::after_repeated_ring(const LastRing &last, LocalMinute counts_after, LocalSecond now) const
{
    const int64_t since_last_ms = static_cast<int64_t>(clock_.now_ms() - last.began_at_ms);
    const bool is_too_soon = since_last_ms + (LocalSecond(last.minute) * 60 - now) * 1000 < SAME_RING_MS;
    return is_too_soon ? std::max(counts_after, last.minute) : counts_after;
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

/* One that is due now rings, whatever was missed on the days before. What is found is saved when it was told. */
void SavedAlarms::find_missed(LocalMinute now)
{
    if (!is_known(now)) return;
    for (size_t slot = 0; slot < SLOTS; slot++) {
        const std::optional<Alarm> alarm = read(slot);
        if (!alarm || !alarm->is_on || alarm->days || !counts_after_[slot]) continue;
        const LocalMinute upcoming = *next_ring(*alarm, now - MOST_LATE_MIN - 1), last = upcoming - MINUTES_A_DAY;
        if (upcoming <= now || last <= *counts_after_[slot]) continue;
        counts_after_[slot] = now;
        if (!missed_.add(slot, last)) save_if_it_matters(slot);
    }
}

std::optional<MissedAlarm> SavedAlarms::missed() const
{
    const std::optional<MissedAlarms::Missed> missed = missed_.to_tell();
    if (!missed || !last_look_) return std::nullopt;
    const int minute = missed->at % MINUTES_A_DAY, days_ago = *last_look_ / MINUTES_A_DAY - missed->at / MINUTES_A_DAY;
    return MissedAlarm{ missed->slot, uint8_t(minute / 60), uint8_t(minute % 60), days_ago, uint8_t(weekday_of(missed->at)),
                        rings_again(*missed) };
}

RingsAgain SavedAlarms::rings_again(const MissedAlarms::Missed &missed) const
{
    const std::optional<Alarm> alarm = read(missed.slot);
    if (!alarm || alarm->days || alarm->hour * 60 + alarm->minute != missed.at % MINUTES_A_DAY) return RingsAgain::No;
    const std::optional<LocalMinute> at = ring_of(missed.slot, *last_look_);
    if (!at) return RingsAgain::No;
    return *at / MINUTES_A_DAY == *last_look_ / MINUTES_A_DAY ? RingsAgain::Today : RingsAgain::Tomorrow;
}

void SavedAlarms::missed_was_told()
{
    const std::optional<MissedAlarms::Missed> missed = missed_.to_tell();
    if (!missed) return;
    missed_.was_told(missed->at);
    for (size_t slot = 0; slot < SLOTS; slot++) {
        if (!missed_.is_to_tell(slot)) save_if_it_matters(slot);
    }
}

void SavedAlarms::untrue_notice_was_taken_back()
{
    if (const std::optional<size_t> slot = missed_.untrue_notice()) missed_.was_taken_back(*slot);
}

/* Before it rings: what is in the file then decides after a crash. false: it may not ring, and nothing changed. */
bool SavedAlarms::save_ring(size_t slot, LocalMinute at)
{
    const Alarm alarm = *read(slot);
    if (alarm.days && !is_known(at)) return true;
    Alarm rung = alarm;
    rung.is_on = alarm.days != 0;
    if (store_.save_alarm(slot, rung, at) || !is_known(at) || at > known_since_) return true;
    store_.save_alarm(slot, alarm, at);
    return false;
}

std::optional<RungAlarm> SavedAlarms::ring(LocalMinute at, LocalMinute now)
{
    std::optional<RungAlarm> rings;
    for (size_t slot = 0; slot < SLOTS; slot++) {
        if (ring_of(slot, now) == at) {
            const Alarm alarm = *read(slot);
            if (save_ring(slot, at)) {
                if (!rings) rings = { slot, alarm.hour, alarm.minute };
                last_ring_[slot] = { at, clock_.now_ms() };
                settled_until_[slot] = at;
                missed_.rang(slot, at);
            }
        }
        counts_after_[slot] = std::max(counts_after_[slot].value_or(at), at);
    }
    return rings;
}

std::optional<RungAlarm> SavedAlarms::take_due()
{
    if (!is_any_on() && !missed_.is_any()) return std::nullopt;
    const std::optional<LocalSecond> second = time_.read_if_minute_may_have_changed();
    if (!second) return std::nullopt;
    const LocalMinute now = minute_of(*second);
    remember_look(*second);
    find_missed(now);
    const std::optional<LocalMinute> at = earliest_ring(now);
    if (!at || *at > now) return std::nullopt;
    time_.look_again_soon();                /* a later one may be due as well */
    return ring(*at, now);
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
    known_since_ = now - 1;
    missed_.clock_went_back(now);
    for (size_t slot = 0; slot < SLOTS; slot++) {
        counts_after_[slot] = last_ring_[slot] ? after_repeated_ring(*last_ring_[slot], now - 1, *time) : now - 1;
        settled_until_[slot].reset();
        save_if_it_matters(slot);
    }
}
