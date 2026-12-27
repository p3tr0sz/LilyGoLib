#if defined(LVGL_HOST_TEST)
/**
 * @file  missed_alarm_notice_test.cpp
 * @brief The notice of an alarm that did not ring: its words on the day it is shown, that it waits while another message is
 *        open, and that it goes when the clock was wrong.
 */
#include "ringing_watch.h"

namespace {

constexpr uint32_t A_DAY = 24 * AN_HOUR;

typedef std::vector<std::string> Notices;

/* With an alarm at 7:01, asleep from 7:00 on. */
struct WatchThatMissed : RingingWatch {
    explicit WatchThatMissed(uint32_t milliseconds)
    {
        alarms().write(0, once(7, 1));
        sleep(milliseconds);
    }
};

}   // namespace

TEST(missed_alarm_leaves_one_notice_and_no_page)
{
    WatchThatMissed watch(AN_HOUR);
    watch.run(A_MINUTE);
    EXPECT_EQ(watch.shown(), "");
    EXPECT_EQ(s_told.wake_ups, 0);
    EXPECT_EQ(s_told.alerts, 0);
    EXPECT_EQ(s_told.notices, (Notices{ "Missed alarm: 07:01 did not ring. It rings tomorrow at 07:01." }));
}

TEST(notice_of_a_missed_alarm_names_the_day_when_it_was_not_today)
{
    WatchThatMissed watch(A_DAY - AN_HOUR);
    watch.run(1000);
    EXPECT_EQ(s_told.notices.back(), "Missed alarm: 07:01 did not ring yesterday. It rings today at 07:01.");

    WatchThatMissed blocked(AN_HOUR);
    s_told.can_notify = false;
    blocked.run(1000);
    blocked.alarms().write(0, once(9, 0));
    blocked.sleep(2 * A_DAY + 2 * AN_HOUR);
    s_told.can_notify = true;
    blocked.run(1000);
    EXPECT_EQ(s_told.notices, (Notices{ "Missed alarm: 09:00 did not ring. It rings tomorrow at 09:00." }));
}

TEST(notice_of_a_missed_alarm_waits_for_the_open_message)
{
    WatchThatMissed watch(AN_HOUR);
    s_told.can_notify = false;
    watch.run(A_MINUTE);
    EXPECT_TRUE(s_told.notices.empty());
    watch.alarms().remove(0);
    watch.sleep(2 * A_DAY);
    watch.run(1000);
    s_told.can_notify = true;
    watch.run(A_MINUTE);
    EXPECT_EQ(s_told.notices, (Notices{ "Missed alarm: 07:01 did not ring on Saturday." }));
}

TEST(notices_of_alarms_missed_at_once_come_one_by_one)
{
    WatchThatMissed watch(0);
    watch.alarms().write(1, once(7, 30));
    watch.countdown().start(30 * 60);
    watch.sleep(AN_HOUR);
    watch.run(1000);
    EXPECT_TRUE(watch.shown() != "");                       /* the timer rings first */
    EXPECT_TRUE(s_told.notices.empty());
    watch.tap("Stop");
    watch.run(1000);
    EXPECT_EQ(s_told.notices, (Notices{ "Missed alarm: 07:01 did not ring. It rings tomorrow at 07:01.",
                                        "Missed alarm: 07:30 did not ring. It rings tomorrow at 07:30." }));
}

TEST(notice_of_a_missed_alarm_leaves_the_list_when_the_clock_was_wrong)
{
    RingingWatch watch;
    watch.alarms().write(0, once(7, 5));
    watch.alarms().write(2, once(7, 30));
    watch.countdown().start(1);
    watch.run(1000);
    watch.run(A_MINUTE);
    EXPECT_EQ(s_told.list.size(), 1u);                      /* the missed timer */
    watch.network_sets({ 2026, 12, 26, 9, 0, 0 });
    watch.run(1000);
    EXPECT_EQ(s_told.list.size(), 3u);
    watch.network_sets({ 2026, 12, 26, 7, 10, 0 });
    watch.run(1000);
    EXPECT_EQ(s_told.list.size(), 2u);
    EXPECT_EQ(s_told.list.count("alarm-0"), 1u);            /* 7:05 is over by the right time too */
    EXPECT_EQ(s_told.list.count("alarm-2"), 0u);
    watch.network_sets({ 2026, 12, 26, 9, 0, 0 });          /* right after all, and missed */
    watch.run(A_MINUTE);
    EXPECT_EQ(s_told.list.count("alarm-2"), 1u);
}

/* Off since Saturday 7:00. The clock says Monday 9:00 first, then Sunday 9:00: Monday's notice goes, Sunday's stays. */
TEST(notice_that_is_taken_back_does_not_take_the_true_one_of_the_same_alarm_with_it)
{
    RingingWatch watch;
    watch.alarms().write(0, once(7, 1));
    watch.stop();
    watch.rtc.set({ 2026, 12, 28, 9, 0, 0 });
    watch.start();
    watch.run(1000);
    EXPECT_EQ(s_told.notices.size(), 1u);
    watch.network_sets({ 2026, 12, 27, 9, 0, 0 });
    watch.run(1000);
    EXPECT_EQ(s_told.notices.size(), 2u);
    EXPECT_EQ(s_told.list["alarm-0"], "Missed alarm: 07:01 did not ring. It rings tomorrow at 07:01.");
}

/* A message is open when the alarm is found missed; it closes while the timer rings. */
TEST(notice_of_a_missed_alarm_waits_until_the_ring_page_is_closed)
{
    WatchThatMissed watch(AN_HOUR);
    s_told.can_notify = false;
    watch.run(1000);
    watch.countdown().start(1);
    watch.run(2000);
    EXPECT_TRUE(watch.shown() != "");
    s_told.can_notify = true;
    watch.run(1000);
    EXPECT_TRUE(s_told.notices.empty());
    watch.tap("Stop");
    watch.run(1000);
    EXPECT_EQ(s_told.notices.size(), 1u);
}
#endif /* LVGL_HOST_TEST */
