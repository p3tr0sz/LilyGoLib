#include "kept_days.h"

#include <algorithm>

namespace {

/* One of the last seven, or today. */
bool is_shown(int32_t day, int32_t today)
{
    return day <= today && today - day < static_cast<int32_t>(LastDays::COUNT);
}

}   // namespace

const DayOfSteps *KeptDays::find(int32_t day) const
{
    const DayOfSteps *const found = std::find_if(begin(), end(), [day](const DayOfSteps &one) { return one.day == day; });
    return found == end() ? nullptr : found;
}

LastDays KeptDays::last_days(int32_t today) const
{
    LastDays last = { today, {} };
    for (size_t i = 0; i < LastDays::COUNT; i++) {
        const DayOfSteps *const known = find(today - static_cast<int32_t>(LastDays::COUNT - 1 - i));
        if (known) last.steps[i] = known->steps;
    }
    return last;
}

void KeptDays::turn_to(int32_t day)
{
    if (count_ && days_[0].day == day) return;
    if (count_ && days_[0].steps == 0 && !is_shown(days_[0].day, day)) remove(0);
    if (const DayOfSteps *const known = find(day)) {
        const size_t place = known - begin();
        std::rotate(days_.begin(), days_.begin() + place, days_.begin() + place + 1);
    } else {
        make_room(day);
        insert(0, { day, 0 });
    }
}

void KeptDays::add_steps(int32_t day, uint32_t steps)
{
    if (const DayOfSteps *const known = find(day)) {
        days_[known - begin()].steps += steps;
    } else if (count_ && is_shown(day, days_[0].day)) {
        make_room(days_[0].day);
        insert(1, { day, steps });
    }
}

bool KeptDays::append(const DayOfSteps &day)
{
    if (count_ == MOST || find(day.day)) return false;
    insert(count_, day);
    return true;
}

/* For a day that is not there yet, seen from `today`. That may be a wrong date, and so may the day the watch comes from: so
 * if possible one goes that is shown on neither. If there is none, the oldest date goes. The day the watch comes from and the one
 * before it always stay, as after a wrong date the second is the right one. */
void KeptDays::make_room(int32_t today)
{
    constexpr size_t FIRST_THAT_MAY_GO = 2;
    if (count_ < MOST) return;
    const int32_t was_today = days_[0].day;
    for (size_t place = MOST - 1; place >= FIRST_THAT_MAY_GO; place--) {
        if (is_shown(days_[place].day, today) || is_shown(days_[place].day, was_today)) continue;
        remove(place);
        return;
    }
    const auto is_before = [](const DayOfSteps &a, const DayOfSteps &b) { return a.day < b.day; };
    remove(std::min_element(days_.begin() + FIRST_THAT_MAY_GO, days_.end(), is_before) - days_.begin());
}

void KeptDays::insert(size_t place, const DayOfSteps &day)
{
    std::move_backward(days_.begin() + place, days_.begin() + count_, days_.begin() + count_ + 1);
    days_[place] = day;
    count_++;
}

void KeptDays::remove(size_t place)
{
    std::move(days_.begin() + place + 1, days_.begin() + count_, days_.begin() + place);
    count_--;
}

bool operator==(const KeptDays &a, const KeptDays &b)
{
    return std::equal(a.begin(), a.end(), b.begin(), b.end());
}
