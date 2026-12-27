#include "alarm_rule.h"

bool is_real(const Alarm &alarm)
{
    return alarm.hour < 24 && alarm.minute < 60;
}

std::optional<LocalMinute> next_ring(const Alarm &alarm, LocalMinute after)
{
    if (!alarm.is_on || !is_real(alarm)) return std::nullopt;
    const int days = alarm.days & 0x7F;
    const LocalMinute first = after - after % MINUTES_A_DAY + alarm.hour * 60 + alarm.minute;
    for (int day = 0; day <= 7; day++) {
        const LocalMinute at = first + day * MINUTES_A_DAY;
        if (at > after && (days == 0 || (days >> weekday_of(at) & 1))) return at;
    }
    return std::nullopt;
}
