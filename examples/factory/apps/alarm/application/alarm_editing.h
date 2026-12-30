/**
 * @file  alarm_editing.h
 * @brief What a person can do with the alarms of the watch. It has no state of its own: they ring without it.
 *
 * The snooze of an alarm ends when it is deleted, switched off, or gets another time or other days. It goes on when the
 * alarm is only switched on again, or saved as it was: whoever does that wants to be woken.
 */
#pragma once

#include "services/clock/clock.h"

namespace alarms {

struct Change {
    bool is_saved;                          /* false: it holds only until the restart */
    std::optional<uint32_t> rings_in_s;     /* of an alarm that is on and has just got a time or other days, or came on */
    bool ended_snooze;
};

class AlarmEditing {
public:
    typedef std::optional<int64_t> (*TimeOfDay)();      /* as time_of_day_now() */

    AlarmEditing(Alarms &alarms, TimeOfDay time_of_day) : alarms_(alarms), time_of_day_(time_of_day) {}

    std::optional<Alarm> read(size_t slot) const { return alarms_.read(slot); }
    bool has_room() const { return free_slot().has_value(); }
    /* For a person who picks the time of a new one: the time now, or 07:00 when the watch does not know it. */
    Alarm suggested() const;

    Change add(uint8_t hour, uint8_t minute);                       /* on, and rings once */
    Change set_time(size_t slot, uint8_t hour, uint8_t minute);     /* on then: whoever picks a time wants it to ring */
    Change switch_to(size_t slot, bool is_on);
    /* One that rings once and is off comes on when it gets days: mostly it has rung, and whoever picks days wants it to
       ring again. One that has days stays off, as only a person switched it off; without its last day it is one that
       rings once. Taking the days away again switches nothing off. The change says when it rings only
       if the days are others: what was said before is out of date then. */
    Change set_days(size_t slot, uint8_t days);
    Change remove(size_t slot);

    std::optional<Snooze> snoozed() const { return alarms_.snoozed(); }
    bool cancel_snooze();                   /* false: there was none any more */

private:
    std::optional<size_t> free_slot() const;
    Change write(size_t slot, const Alarm &alarm);
    bool end_snooze_of(size_t slot);

    Alarms &alarms_;
    TimeOfDay time_of_day_;
};

/* In all that a person can set. */
bool is_same(const Alarm &one, const Alarm &other);

}   // namespace alarms
