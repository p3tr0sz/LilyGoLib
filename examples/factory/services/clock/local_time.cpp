#include "local_time.h"

namespace {

bool is_leap_year(int year)
{
    return year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
}

int days_in(int year, int month)
{
    static constexpr int DAYS[] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    return month == 2 && is_leap_year(year) ? 29 : DAYS[month - 1];
}

}   // namespace

bool is_real(const LocalTime &time)
{
    return time.year >= 1970 && time.year <= 2099 && time.month >= 1 && time.month <= 12 &&
           time.day >= 1 && time.day <= days_in(time.year, time.month) &&
           time.hour >= 0 && time.hour < 24 && time.minute >= 0 && time.minute < 60 &&
           time.second >= 0 && time.second < 60;
}

LocalSecond second_of(const LocalTime &time)
{
    int days = time.day - 1;
    for (int year = 1970; year < time.year; year++) days += is_leap_year(year) ? 366 : 365;
    for (int month = 1; month < time.month; month++) days += days_in(time.year, month);
    return ((LocalSecond(days) * 24 + time.hour) * 60 + time.minute) * 60 + time.second;
}

int weekday_of(LocalMinute minute)
{
    constexpr int THURSDAY = 4;                     /* the first of January 1970 */
    return (minute / MINUTES_A_DAY + THURSDAY) % 7;
}
