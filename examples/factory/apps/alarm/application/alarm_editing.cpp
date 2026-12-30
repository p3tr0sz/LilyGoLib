#include "alarm_editing.h"

namespace alarms {

static constexpr Change NOT_DONE = { false, std::nullopt, false };

static bool rings_at_the_same_times(const Alarm &one, const Alarm &other)
{
    return one.hour == other.hour && one.minute == other.minute && one.days == other.days;
}

bool is_same(const Alarm &one, const Alarm &other)
{
    return one.is_on == other.is_on && rings_at_the_same_times(one, other);
}

std::optional<size_t> AlarmEditing::free_slot() const
{
    for (size_t slot = 0; slot < Alarms::SLOTS; slot++) {
        if (!read(slot)) return slot;
    }
    return std::nullopt;
}

Alarm AlarmEditing::suggested() const
{
    Alarm alarm;
    if (const std::optional<int64_t> now = time_of_day_()) {
        alarm.hour = static_cast<uint8_t>(*now / 3600 % 24);
        alarm.minute = static_cast<uint8_t>(*now / 60 % 60);
    }
    return alarm;
}

Change AlarmEditing::add(uint8_t hour, uint8_t minute)
{
    const std::optional<size_t> slot = free_slot();
    if (!slot) return NOT_DONE;
    Change change = write(*slot, { hour, minute, 0, true });
    change.rings_in_s = alarms_.rings_in_s(*slot);
    return change;
}

Change AlarmEditing::set_time(size_t slot, uint8_t hour, uint8_t minute)
{
    const std::optional<Alarm> alarm = read(slot);
    if (!alarm) return NOT_DONE;
    Change change = write(slot, { hour, minute, alarm->days, true });
    change.rings_in_s = alarms_.rings_in_s(slot);
    return change;
}

Change AlarmEditing::switch_to(size_t slot, bool is_on)
{
    std::optional<Alarm> alarm = read(slot);
    if (!alarm) return NOT_DONE;
    alarm->is_on = is_on;
    Change change = write(slot, *alarm);
    change.rings_in_s = alarms_.rings_in_s(slot);
    return change;
}

Change AlarmEditing::set_days(size_t slot, uint8_t days)
{
    std::optional<Alarm> alarm = read(slot);
    if (!alarm) return NOT_DONE;
    const bool are_other_days = days != alarm->days;
    const bool comes_on = !alarm->is_on && alarm->days == 0 && days != 0;
    alarm->days = days;
    alarm->is_on = alarm->is_on || comes_on;
    Change change = write(slot, *alarm);
    if (are_other_days) change.rings_in_s = alarms_.rings_in_s(slot);
    return change;
}

/* Also what did not change: the service writes it again when the last writing failed. */
Change AlarmEditing::write(size_t slot, const Alarm &alarm)
{
    const std::optional<Alarm> before = read(slot);
    const bool is_saved = alarms_.write(slot, alarm);
    const bool goes_on = before && rings_at_the_same_times(*before, alarm) && (alarm.is_on || !before->is_on);
    return { is_saved, std::nullopt, !goes_on && end_snooze_of(slot) };
}

Change AlarmEditing::remove(size_t slot)
{
    const bool is_saved = alarms_.remove(slot);
    return { is_saved, std::nullopt, end_snooze_of(slot) };
}

bool AlarmEditing::end_snooze_of(size_t slot)
{
    const std::optional<Snooze> snooze = snoozed();
    return snooze && snooze->slot == slot && cancel_snooze();
}

bool AlarmEditing::cancel_snooze()
{
    if (!snoozed()) return false;
    alarms_.cancel_snooze();
    return true;
}

}   // namespace alarms
