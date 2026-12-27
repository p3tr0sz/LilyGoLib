#include "alarm_slot.h"

#include "saved_minute.h"

#include <algorithm>

std::optional<Alarm> AlarmSlot::read() const
{
    std::optional<Alarm> alarm = store_.alarm(slot_);
    if (!alarm || !is_real(*alarm)) return std::nullopt;
    alarm->days &= 0x7F;
    return alarm;
}

bool AlarmSlot::is_on() const
{
    const std::optional<Alarm> alarm = read();
    return alarm && alarm->is_on;
}

bool AlarmSlot::write(const Alarm &alarm, const std::optional<ClockLook> &now)
{
    counts_after_ = now ? std::make_optional(now->minute()) : std::nullopt;
    if (now && last_ring_ && now->minute() < last_ring_->minute) last_ring_.reset();
    settled_until_.reset();
    const bool has_minute = alarm.is_on && now && is_known(now->minute());
    return store_.save_alarm(slot_, alarm, has_minute ? counts_after_ : std::nullopt);
}

void AlarmSlot::save_if_it_matters()
{
    const std::optional<Alarm> alarm = read();
    const std::optional<LocalMinute> saved = store_.counts_after(slot_);
    if (!alarm || !alarm->is_on || !counts_after_ || !is_known(*counts_after_)) return;
    if (saved && is_known(*saved) && next_ring(*alarm, *saved) == next_ring(*alarm, *counts_after_)) return;
    store_.save_alarm(slot_, alarm, counts_after_);
}

void AlarmSlot::first_look(LocalMinute now)
{
    if (!counts_after_) counts_after_ = now;
}

/* With a minute that is still a little ahead all is settled until now. */
std::optional<LocalMinute> AlarmSlot::settled_by(LocalMinute now) const
{
    if (still_counts(settled_until_, now)) return settled_until_;
    return may_count_later(settled_until_, now) ? std::make_optional(now) : std::nullopt;
}

/* At the first look, or when Network Time set a clock that ran from 2000 on. Without a minute in the file the first look
 * only remembers the minute, and a clock that was set rings up to ten minutes late, but tells nothing of what is older. */
void AlarmSlot::clock_became_known(LocalMinute now)
{
    const LocalMinute without_the_file = counts_after_ ? now - Alarms::MOST_LATE_MIN - 1 : now;
    settled_until_ = store_.counts_after(slot_);
    counts_after_ = settled_by(now).value_or(without_the_file);
    if (!may_count_later(settled_until_, now)) save_if_it_matters();
}

/* It was behind: what it jumped over may be settled. */
void AlarmSlot::clock_jumped_forward(LocalMinute now)
{
    const std::optional<LocalMinute> settled = settled_by(now);
    if (settled <= counts_after_) return;
    counts_after_ = settled;
    save_if_it_matters();
}

void AlarmSlot::clock_went_back(const ClockLook &now, bool was_wrong_since_the_start)
{
    LocalMinute counts_after = now.minute() - 1;
    if (was_wrong_since_the_start && still_counts(settled_until_, now.minute())) counts_after = *settled_until_;
    if (last_ring_) counts_after = after_repeated_ring(std::min(counts_after, now.minute()), now);
    counts_after_ = counts_after;
    if (settled_until_ > counts_after_) settled_until_.reset();     /* that minute comes again */
}

void AlarmSlot::person_set_the_clock(const ClockLook &now)
{
    counts_after_ = after_repeated_ring(now.minute() - 1, now);
    settled_until_.reset();
    if (rang_late()) store_.save_alarm(slot_, read(), std::nullopt);
    save_if_it_matters();
}

std::optional<LocalMinute> AlarmSlot::late_ring() const
{
    const std::optional<Alarm> alarm = read();
    return alarm && !alarm->is_on ? store_.counts_after(slot_) : std::nullopt;
}

void AlarmSlot::come_on_again_if_too_early(const ClockLook &now)
{
    const std::optional<LocalMinute> rang = late_ring();
    if (!rang || !is_known(*rang) || !is_known(now.minute()) || *rang <= now.minute()) return;
    if (last_ring_ ? is_same_ring(now) : still_counts(rang, now.minute())) return;      /* only a small correction */
    std::optional<Alarm> alarm = read();
    alarm->is_on = true;
    counts_after_ = now.minute() - 1;
    settled_until_.reset();
    store_.save_alarm(slot_, alarm, counts_after_);
}

/* Asked for the moment when the minute of the last ring comes again, or came. */
bool AlarmSlot::is_same_ring(const ClockLook &now) const
{
    const int64_t since_ms = static_cast<int64_t>(now.at_ms - last_ring_->began_at_ms);
    return since_ms + (LocalSecond(last_ring_->minute) * 60 - now.second) * 1000 < SAME_RING_MS;
}

LocalMinute AlarmSlot::after_repeated_ring(LocalMinute counts_after, const ClockLook &now) const
{
    return last_ring_ && is_same_ring(now) ? std::max(counts_after, last_ring_->minute) : counts_after;
}

std::optional<LocalMinute> AlarmSlot::next_ring_at(LocalMinute now) const
{
    const std::optional<Alarm> alarm = read();
    if (!alarm) return std::nullopt;
    return next_ring(*alarm, std::max(counts_after_.value_or(now), now - Alarms::MOST_LATE_MIN - 1));
}

std::optional<LocalMinute> AlarmSlot::take_missed(LocalMinute now)
{
    const std::optional<Alarm> alarm = read();
    if (!alarm || alarm->days || !counts_after_) return std::nullopt;
    const std::optional<LocalMinute> upcoming = next_ring(*alarm, now - Alarms::MOST_LATE_MIN - 1);     /* none: it is off */
    if (!upcoming || *upcoming <= now) return std::nullopt;
    const LocalMinute last = *upcoming - MINUTES_A_DAY;
    if (last <= *counts_after_) return std::nullopt;
    counts_after_ = now;
    return last;
}

bool AlarmSlot::begin_ring(LocalMinute at, Due due, uint64_t now_ms)
{
    const Alarm alarm = *read();
    const std::optional<LocalMinute> before = store_.counts_after(slot_);
    const bool is_late = due == Due::BeforeTheStart;
    Alarm rung = alarm;
    rung.is_on = alarm.days != 0;
    const std::optional<LocalMinute> counts_after = rung.is_on || is_late ? std::make_optional(at) : std::nullopt;
    const auto save = [&] { return store_.save_alarm(slot_, rung, counts_after); };
    if (!alarm.days || is_known(at)) {
        if (!save() && is_late && !save()) {
            store_.save_alarm(slot_, alarm, before);
            return false;
        }
    }
    last_ring_ = LastRing{ at, now_ms };
    settled_until_ = at;
    return true;
}

void AlarmSlot::is_over_until(LocalMinute at)
{
    counts_after_ = std::max(counts_after_.value_or(at), at);
}
