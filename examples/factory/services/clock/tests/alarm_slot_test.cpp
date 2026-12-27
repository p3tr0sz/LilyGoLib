#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  alarm_slot_test.cpp
 * @brief Host tests for one alarm and the minute after which it counts: what it leaves in the file and when it rings next.
 */
#include "tools/host_test.h"

#include "fake_clock_parts.h"
#include "services/clock/alarm_slot.h"

namespace {

constexpr uint8_t EVERY_DAY = 0x7F;
constexpr size_t SLOT = 2;

typedef std::optional<LocalMinute> Minute;

LocalMinute at(int hour, int minute, int day = 26)
{
    return minute_of(second_of({ 2026, 12, day, hour, minute, 0 }));
}

/* So many seconds after seven, by the clock and by the milliseconds. */
ClockLook look(int seconds)
{
    return { LocalSecond(at(7, 0)) * 60 + seconds, uint64_t(1000000 + seconds * 1000) };
}

struct OneAlarm {
    explicit OneAlarm(const Alarm &alarm) { slot.write(alarm, look(0)); }

    Minute saved() { return store.minutes[SLOT]; }

    FakeClockStore store;
    AlarmSlot slot{ store, SLOT };
};

}   // namespace

TEST(alarm_is_saved_with_its_minute_only_when_it_is_on_and_the_time_is_known)
{
    OneAlarm alarm(once(7, 30));
    EXPECT_EQ(alarm.saved(), Minute(at(7, 0)));
    EXPECT_FALSE(alarm.store.minutes[0].has_value());
    alarm.slot.write({ 7, 30, 0, false }, look(0));
    EXPECT_FALSE(alarm.saved().has_value());
    alarm.slot.write(once(7, 30), std::nullopt);
    EXPECT_FALSE(alarm.saved().has_value());
    alarm.slot.write(once(7, 30), ClockLook{ 3600, 0 });
    EXPECT_FALSE(alarm.saved().has_value());
    EXPECT_TRUE(alarm.slot.is_on());
    EXPECT_TRUE(alarm.slot.remove());
    EXPECT_FALSE(alarm.slot.is_on());
}

TEST(alarm_rings_next_after_its_minute_and_at_most_ten_minutes_late)
{
    OneAlarm alarm(once(7, 30));
    EXPECT_EQ(alarm.slot.next_ring_at(at(7, 0)), Minute(at(7, 30)));
    EXPECT_EQ(alarm.slot.next_ring_at(at(7, 40)), Minute(at(7, 30)));
    EXPECT_EQ(alarm.slot.next_ring_at(at(7, 41)), Minute(at(7, 30, 27)));
    alarm.slot.is_over_until(at(7, 30));
    alarm.slot.is_over_until(at(7, 10));
    EXPECT_EQ(alarm.slot.next_ring_at(at(7, 40)), Minute(at(7, 30, 27)));
}

TEST(alarm_is_missed_once_when_it_is_over_by_more_than_ten_minutes)
{
    OneAlarm alarm(once(7, 30));
    EXPECT_FALSE(alarm.slot.take_missed(at(7, 40)).has_value());
    EXPECT_EQ(alarm.slot.take_missed(at(7, 41)), Minute(at(7, 30)));
    EXPECT_FALSE(alarm.slot.take_missed(at(7, 41)).has_value());
    for (const Alarm &other : { on_days(EVERY_DAY, 7, 30), Alarm{ 7, 30, 0, false } }) {
        OneAlarm not_told(other);
        EXPECT_FALSE(not_told.slot.take_missed(at(9, 0)).has_value());
    }
}

TEST(ring_leaves_its_minute_with_an_alarm_that_stays_on_or_rang_late)
{
    OneAlarm with_days(on_days(EVERY_DAY, 7, 1));
    EXPECT_TRUE(with_days.slot.begin_ring(at(7, 1), AlarmSlot::Due::InItsMinute, 0));
    EXPECT_EQ(with_days.saved(), Minute(at(7, 1)));
    EXPECT_FALSE(with_days.slot.rang_late());

    OneAlarm in_time(once(7, 1));
    EXPECT_TRUE(in_time.slot.begin_ring(at(7, 1), AlarmSlot::Due::InItsMinute, 0));
    EXPECT_FALSE(in_time.slot.is_on());
    EXPECT_FALSE(in_time.slot.rang_late());

    OneAlarm late(once(7, 1));
    EXPECT_TRUE(late.slot.begin_ring(at(7, 1), AlarmSlot::Due::BeforeTheStart, 0));
    EXPECT_FALSE(late.slot.is_on());
    EXPECT_TRUE(late.slot.rang_late());
    EXPECT_EQ(late.saved(), Minute(at(7, 1)));
}

TEST(ring_that_cannot_be_saved_begins_only_in_its_minute)
{
    OneAlarm alarm(once(7, 1));
    alarm.store.is_writable = false;
    EXPECT_FALSE(alarm.slot.begin_ring(at(7, 1), AlarmSlot::Due::BeforeTheStart, 0));
    EXPECT_TRUE(alarm.slot.is_on());
    EXPECT_EQ(alarm.saved(), Minute(at(7, 0)));
    EXPECT_TRUE(alarm.slot.begin_ring(at(7, 1), AlarmSlot::Due::InItsMinute, 0));
}

/* It rang at 7:01, and the clock was put back by seconds: the new alarm is another one, although it has the same minute. */
TEST(alarm_written_after_the_clock_went_back_rings_although_the_old_one_rang_in_that_minute)
{
    for (const bool is_written_anew : { false, true }) {
        OneAlarm alarm(on_days(EVERY_DAY, 7, 1));
        alarm.slot.begin_ring(at(7, 1), AlarmSlot::Due::InItsMinute, look(60).at_ms);
        alarm.slot.is_over_until(at(7, 1));
        const ClockLook corrected = { look(50).second, look(65).at_ms };
        alarm.slot.clock_went_back(corrected, false);
        if (is_written_anew) alarm.slot.write(on_days(EVERY_DAY, 7, 1), corrected);
        alarm.slot.clock_went_back({ look(49).second, look(66).at_ms }, false);
        EXPECT_EQ(alarm.slot.next_ring_at(at(7, 0)), Minute(at(7, 1, is_written_anew ? 26 : 27)));
    }
}
#endif /* LIFECYCLE_HOST_TEST */
