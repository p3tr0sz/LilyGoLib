#include "saved_alarms.h"

#include "saved_minute.h"

#include <algorithm>
#include <utility>

std::optional<Alarm> SavedAlarms::read(size_t slot) const
{
    return slot < SLOTS ? slots_[slot].read() : std::nullopt;
}

bool SavedAlarms::write(size_t slot, const Alarm &alarm)
{
    if (slot >= SLOTS || !is_real(alarm)) return false;
    return slots_[slot].write(alarm, read_time() ? last_look_ : std::nullopt);
}

bool SavedAlarms::remove(size_t slot)
{
    return slot < SLOTS && slots_[slot].remove();
}

/* Also without an alarm that is on: one may come on again, or a notice have to go. */
bool SavedAlarms::needs_the_time() const
{
    return missed_.is_any() || std::any_of(slots_.begin(), slots_.end(), [](const AlarmSlot &slot) {
        return slot.is_on() || slot.rang_late();
    });
}

bool SavedAlarms::read_time()
{
    const std::optional<LocalSecond> second = time_.read();
    if (second) remember_look(*second);
    return second.has_value();
}

void SavedAlarms::remember_look(LocalSecond second)
{
    const ClockLook look = { second, clock_.now_ms() };
    const LocalMinute now = look.minute();
    const std::optional<ClockLook> last = std::exchange(last_look_, look);
    const bool became_known = is_known(now) && !(last && is_known(last->minute()));
    const bool went_back = last && now < last->minute();
    const bool jumped_forward = last && has_jumped_forward(*last, look);
    if (went_back || jumped_forward) {
        for (AlarmSlot &slot : slots_) slot.come_on_again_if_too_early(look);
    }
    if (became_known) {
        known_since_ = now;
        for (AlarmSlot &slot : slots_) slot.clock_became_known(now);
    } else if (went_back) {
        clock_went_back(look);
    } else if (jumped_forward) {
        for (AlarmSlot &slot : slots_) slot.clock_jumped_forward(look);
    }
    for (AlarmSlot &slot : slots_) slot.first_look(now);
}

/* By more than the time that went by: asleep the clock only goes on. */
bool SavedAlarms::has_jumped_forward(const ClockLook &last, const ClockLook &look)
{
    constexpr LocalSecond MORE_THAN_A_CORRECTION_S = 2 * 60;
    return look.second - last.second - static_cast<LocalSecond>((look.at_ms - last.at_ms) / 1000) > MORE_THAN_A_CORRECTION_S;
}

/* To a time before the first look: then it was wrong since the start, and what happened before counts again. */
void SavedAlarms::clock_went_back(const ClockLook &look)
{
    const LocalMinute now = look.minute();
    const bool was_wrong_since_the_start = now < known_since_;
    missed_.clock_went_back(now);
    for (size_t slot = 0; slot < SLOTS; slot++) {
        slots_[slot].clock_went_back(look, was_wrong_since_the_start);
        if (!missed_.is_to_tell(slot)) slots_[slot].save_if_it_matters();
    }
    known_since_ = std::min(known_since_, now);
}

void SavedAlarms::person_set_the_time_of_day()
{
    const std::optional<LocalSecond> second = time_.read();
    if (!second) return;
    time_.look_again_soon();
    const ClockLook look = { *second, clock_.now_ms() };
    if (last_look_ && last_look_->minute() == look.minute()) return;
    last_look_ = look;
    known_since_ = look.minute() - 1;
    missed_.clock_went_back(look.minute());
    for (AlarmSlot &slot : slots_) slot.person_set_the_clock(look);
}

std::optional<LocalMinute> SavedAlarms::earliest_ring(LocalMinute now) const
{
    std::optional<LocalMinute> earliest;
    for (const AlarmSlot &slot : slots_) {
        const std::optional<LocalMinute> at = slot.next_ring_at(now);
        if (at && (!earliest || *at < *earliest)) earliest = at;
    }
    return earliest;
}

/* What is found is saved when it was told. */
void SavedAlarms::find_missed(LocalMinute now)
{
    if (!is_known(now)) return;
    for (size_t slot = 0; slot < SLOTS; slot++) {
        const std::optional<LocalMinute> at = slots_[slot].take_missed(now);
        if (at && !missed_.add(slot, *at)) slots_[slot].save_if_it_matters();
    }
}

std::optional<RungAlarm> SavedAlarms::ring(LocalMinute at, LocalMinute now)
{
    const AlarmSlot::Due due = at <= known_since_ ? AlarmSlot::Due::BeforeTheStart : AlarmSlot::Due::InItsMinute;
    std::optional<RungAlarm> rings;
    for (size_t slot = 0; slot < SLOTS; slot++) {
        if (slots_[slot].next_ring_at(now) == at) {
            const Alarm alarm = *slots_[slot].read();
            if (slots_[slot].begin_ring(at, due, clock_.now_ms())) {
                if (!rings) rings = { slot, alarm.hour, alarm.minute };
                missed_.rang(slot, at);
            } else if (!alarm.days) {
                missed_.add(slot, at);
            }
        }
        slots_[slot].is_over_until(at);
    }
    return rings;
}

void SavedAlarms::follow_the_clock()
{
    if (!needs_the_time()) return;
    const std::optional<LocalSecond> second = time_.read_if_minute_may_have_changed();
    if (!second) return;
    remember_look(*second);
    may_be_due_ = true;
}

std::optional<RungAlarm> SavedAlarms::take_due()
{
    follow_the_clock();
    if (!may_be_due_) return std::nullopt;
    const LocalMinute now = last_look_->minute();
    find_missed(now);
    const std::optional<LocalMinute> at = earliest_ring(now);
    may_be_due_ = at && *at <= now;         /* after this one a later one may be, too */
    return may_be_due_ ? ring(*at, now) : std::nullopt;
}

std::optional<uint32_t> SavedAlarms::rings_in_s(size_t slot)
{
    if (slot >= SLOTS || !read_time()) return std::nullopt;
    const std::optional<LocalMinute> at = slots_[slot].next_ring_at(last_look_->minute());
    if (!at) return std::nullopt;
    return static_cast<uint32_t>(std::max<LocalSecond>(LocalSecond(*at) * 60 - last_look_->second, 0));
}

uint32_t SavedAlarms::next_wake_ms()
{
    constexpr LocalSecond SURELY_IN_THE_MINUTE_MS = 500;
    if (!needs_the_time() || !read_time()) return 0;
    const std::optional<LocalMinute> at = earliest_ring(last_look_->minute());
    if (!at) return 0;
    if (*at <= last_look_->minute()) return 1;
    return static_cast<uint32_t>((LocalSecond(*at) * 60 - last_look_->second) * 1000 + SURELY_IN_THE_MINUTE_MS);
}

std::optional<MissedAlarm> SavedAlarms::missed() const
{
    const std::optional<MissedAlarms::Missed> missed = missed_.to_tell();
    if (!missed || !last_look_) return std::nullopt;
    const int minute = missed->at % MINUTES_A_DAY, days_ago = last_look_->minute() / MINUTES_A_DAY - missed->at / MINUTES_A_DAY;
    return MissedAlarm{ missed->slot, uint8_t(minute / 60), uint8_t(minute % 60), days_ago, uint8_t(weekday_of(missed->at)),
                        rings_again(*missed) };
}

RingsAgain SavedAlarms::rings_again(const MissedAlarms::Missed &missed) const
{
    const std::optional<Alarm> alarm = read(missed.slot);
    if (!alarm || alarm->days || alarm->hour * 60 + alarm->minute != missed.at % MINUTES_A_DAY) return RingsAgain::No;
    const LocalMinute now = last_look_->minute();
    const std::optional<LocalMinute> at = slots_[missed.slot].next_ring_at(now);
    if (!at) return RingsAgain::No;
    return *at / MINUTES_A_DAY == now / MINUTES_A_DAY ? RingsAgain::Today : RingsAgain::Tomorrow;
}

void SavedAlarms::missed_was_told()
{
    const std::optional<MissedAlarms::Missed> missed = missed_.to_tell();
    if (!missed) return;
    for (size_t slot = 0; slot < SLOTS; slot++) {
        if (missed_.was_told(slot, missed->at)) slots_[slot].save_if_it_matters();
    }
}

void SavedAlarms::untrue_notice_was_taken_back()
{
    if (const std::optional<size_t> slot = missed_.untrue_notice()) missed_.was_taken_back(*slot);
}
