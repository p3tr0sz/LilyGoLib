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

/* For a day that is not there yet, seen from `today`, which may be a wrong date: so if possible one goes that was not shown on
 * the day before that either. One that is not shown today is always there: besides the new day only six are. */
void KeptDays::make_room(int32_t today)
{
    if (count_ < MOST) return;
    const int32_t was_today = days_[0].day;
    size_t place = MOST - 1;
    while (place > 0 && (is_shown(days_[place].day, today) || is_shown(days_[place].day, was_today))) place--;
    if (place == 0) {
        place = MOST - 1;
        while (place > 0 && is_shown(days_[place].day, today)) place--;
    }
    remove(place);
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
