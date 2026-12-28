#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  kept_days_test.cpp
 * @brief Host tests for which days are kept: a week of ordinary days, wrong dates in between, days without a step.
 */
#include "tools/host_test.h"

#include "kept.h"

#include <map>
#include <optional>
#include <random>
#include <utility>
#include <vector>

namespace {

constexpr int32_t TODAY = 20449;
constexpr int32_t FAR_AHEAD = 30000, LONG_AGO = 20100;

/* `count` days one after the other up to `last`, the first with 1 step, the next with 2. */
KeptDays days_up_to(int32_t last, int count)
{
    KeptDays days;
    for (int i = 0; i < count; i++) {
        days.turn_to(last - count + 1 + i);
        days.add_steps(last - count + 1 + i, i + 1);
    }
    return days;
}

void visit(KeptDays &days, int32_t day, uint32_t steps)
{
    days.turn_to(day);
    if (steps) days.add_steps(day, steps);
}

typedef std::vector<int> Counts;            /* oldest first; -1: nobody counted */

Counts shown(const KeptDays &days, int32_t today)
{
    Counts counts;
    const LastDays last = days.last_days(today);
    EXPECT_EQ(last.today, today);
    for (const std::optional<uint32_t> &steps : last.steps) counts.push_back(steps ? static_cast<int>(*steps) : -1);
    return counts;
}

}   // namespace

TEST(kept_days_start_with_none)
{
    const KeptDays days;
    EXPECT_TRUE(days.today() == nullptr && days.find(TODAY) == nullptr && days.begin() == days.end());
    EXPECT_TRUE(shown(days, TODAY) == Counts(7, -1));
}

TEST(kept_days_show_the_last_seven_with_today_at_the_end)
{
    EXPECT_TRUE(shown(days_up_to(TODAY, 1), TODAY) == (Counts{ -1, -1, -1, -1, -1, -1, 1 }));
    EXPECT_TRUE(shown(days_up_to(TODAY, 7), TODAY) == (Counts{ 1, 2, 3, 4, 5, 6, 7 }));
    EXPECT_TRUE(shown(days_up_to(TODAY, 8), TODAY) == (Counts{ 2, 3, 4, 5, 6, 7, 8 }));
    EXPECT_TRUE(shown(days_up_to(TODAY, 20), TODAY) == (Counts{ 14, 15, 16, 17, 18, 19, 20 }));
}

TEST(kept_days_a_day_without_a_step_was_counted_and_one_that_was_left_out_was_not)
{
    KeptDays days = days_up_to(TODAY, 2);
    visit(days, TODAY + 1, 0);
    visit(days, TODAY + 3, 5);
    EXPECT_TRUE(shown(days, TODAY + 3) == (Counts{ -1, -1, 1, 2, 0, -1, 5 }));
}

TEST(kept_days_are_in_the_order_in_which_the_watch_was_at_them_with_late_steps_right_after_today)
{
    KeptDays days = kept({ { TODAY, 1 }, { TODAY - 1, 2 }, { TODAY - 3, 3 } });
    days.turn_to(TODAY - 3);
    EXPECT_TRUE(days == kept({ { TODAY - 3, 3 }, { TODAY, 1 }, { TODAY - 1, 2 } }));
    days.turn_to(TODAY);
    days.add_steps(TODAY - 2, 4);
    EXPECT_TRUE(days == kept({ { TODAY, 1 }, { TODAY - 2, 4 }, { TODAY - 3, 3 }, { TODAY - 1, 2 } }));
}

/* The steps of a wrong date ahead are not lost and not moved: they are there when that day comes. */
TEST(kept_days_steps_of_a_wrong_date_ahead_wait_for_that_day)
{
    for (const auto &[worn, ahead] : { std::pair{ 1, 7 }, { 2, 6 }, { 7, 2 }, { 20, 2 } }) {
        KeptDays days = days_up_to(TODAY, worn);
        visit(days, TODAY + ahead, 40);
        for (int32_t day = TODAY; day <= TODAY + ahead; day++) visit(days, day, 0);
        EXPECT_EQ(days.today()->steps, 40u);
    }
}

TEST(kept_days_of_more_than_a_week_ago_are_not_shown)
{
    KeptDays days = days_up_to(TODAY, 3);
    visit(days, TODAY + 6, 9);
    EXPECT_TRUE(shown(days, TODAY + 6) == (Counts{ 3, -1, -1, -1, -1, -1, 9 }));
    visit(days, TODAY + 7, 9);
    EXPECT_TRUE(shown(days, TODAY + 7) == (Counts{ -1, -1, -1, -1, -1, 9, 9 }));
}

TEST(kept_days_one_visit_to_a_wrong_date_loses_none_of_the_seven)
{
    for (const int32_t wrong : { FAR_AHEAD, LONG_AGO, TODAY + 1, TODAY + 7, TODAY - 7, TODAY - 8 }) {
        for (const uint32_t steps : { 0, 40 }) {
            KeptDays days = days_up_to(TODAY, 20);
            visit(days, wrong, steps);
            EXPECT_EQ(days.today()->day, wrong);
            days.turn_to(TODAY);
            EXPECT_TRUE(shown(days, TODAY) == (Counts{ 14, 15, 16, 17, 18, 19, 20 }));
        }
    }
}

TEST(kept_days_a_wrong_date_with_steps_does_not_push_out_a_day_later_on)
{
    KeptDays days = days_up_to(TODAY, 7);
    visit(days, FAR_AHEAD, 40);
    for (int32_t day = TODAY; day < TODAY + 20; day++) {
        visit(days, day, 0);
        for (int i = 0; i < 7; i++) EXPECT_TRUE(days.find(day - i) != nullptr);
    }
    EXPECT_TRUE(days.find(FAR_AHEAD) == nullptr);
}

TEST(kept_days_any_number_of_wrong_dates_without_a_step_loses_nothing)
{
    KeptDays days = days_up_to(TODAY, 7);
    for (int32_t i = 0; i < 20; i++) visit(days, i % 2 ? FAR_AHEAD + 50 * i : LONG_AGO - 50 * i, 0);
    days.turn_to(TODAY);
    EXPECT_TRUE(shown(days, TODAY) == (Counts{ 1, 2, 3, 4, 5, 6, 7 }));
}

/* From one wrong date to the next the watch was at each: the days of longest ago make room. */
TEST(kept_days_with_steps_on_many_wrong_dates_keep_the_newest_and_today)
{
    KeptDays days = days_up_to(TODAY, 7);
    for (int i = 0; i < 3; i++) visit(days, FAR_AHEAD + 50 * i, 9);
    days.turn_to(TODAY);
    EXPECT_TRUE(shown(days, TODAY) == (Counts{ -1, -1, 3, 4, 5, 6, 7 }));
}

/* The days before today that the bits of `worn` say, yesterday first; each has 100 steps and its age. */
static KeptDays days_worn(unsigned worn)
{
    KeptDays days;
    for (int ago = 9; ago >= 1; ago--) {
        if (worn >> (ago - 1) & 1) visit(days, TODAY - ago, 100 + ago);
    }
    visit(days, TODAY, 100);
    return days;
}

static constexpr unsigned EVERY_WAY_TO_WEAR_IT = 1 << 9;

TEST(kept_days_no_single_wrong_date_costs_any_of_the_seven_whatever_days_were_worn)
{
    std::vector<int32_t> wrong_dates = { TODAY - 400, TODAY + 400 };
    for (int32_t off = 1; off <= 14; off++) wrong_dates.insert(wrong_dates.end(), { TODAY - off, TODAY + off });
    int lost = 0;
    for (unsigned worn = 0; worn < EVERY_WAY_TO_WEAR_IT; worn++) {
        const Counts before = shown(days_worn(worn), TODAY);
        for (const int32_t wrong : wrong_dates) {
            for (const uint32_t steps : { 0, 40 }) {
                KeptDays days = days_worn(worn);
                visit(days, wrong, steps);
                days.turn_to(TODAY);
                const Counts after = shown(days, TODAY);
                for (int i = 0; i < 7; i++) lost += before[i] >= 0 && after[i] < before[i];
            }
        }
    }
    EXPECT_EQ(lost, 0);
}

TEST(kept_days_no_two_wrong_dates_in_a_row_cost_today_whatever_days_were_worn)
{
    int lost = 0;
    for (unsigned worn = 0; worn < EVERY_WAY_TO_WEAR_IT; worn++) {
        const KeptDays before = days_worn(worn);
        for (int32_t first = -9; first <= 9; first++) {
            for (int32_t second = -9; second <= 9; second++) {
                if (first == 0 || second == 0) continue;
                KeptDays days = before;
                visit(days, TODAY + first, worn % 2 * 40);
                visit(days, TODAY + second, worn / 2 % 2 * 40);
                days.turn_to(TODAY);
                lost += days.today()->steps != 100;
            }
        }
    }
    EXPECT_EQ(lost, 0);
}

/* Eight days are kept, all but the day before yesterday were worn. */
static KeptDays days_without_the_day_before_yesterday()
{
    KeptDays days;
    for (const int32_t ago : { 8, 7, 6, 5, 4, 3, 1, 0 }) visit(days, TODAY - ago, 100 + ago);
    return days;
}

/* The visited day shows 0 from then on: the clock goes on from it, as from a day without a step. */
TEST(kept_days_a_wrong_date_on_a_day_nobody_counted_loses_none_of_the_seven)
{
    KeptDays days = days_without_the_day_before_yesterday();
    days.turn_to(TODAY - 2);
    days.turn_to(TODAY);
    EXPECT_TRUE(shown(days, TODAY) == (Counts{ 106, 105, 104, 103, 0, 101, 100 }));
}

TEST(kept_days_two_wrong_dates_in_a_row_without_a_step_keep_today)
{
    KeptDays days = days_without_the_day_before_yesterday();
    days.turn_to(TODAY - 2);
    days.turn_to(TODAY - 1);
    days.turn_to(TODAY);
    EXPECT_EQ(days.today()->steps, 100u);
}

TEST(kept_days_late_steps_go_to_their_own_day)
{
    KeptDays days = days_up_to(TODAY, 3);
    visit(days, TODAY + 3, 0);
    for (const int32_t late : { TODAY, TODAY + 1, TODAY + 2 }) days.add_steps(late, 100);
    days.add_steps(TODAY + 1, 11);
    EXPECT_TRUE(shown(days, TODAY + 3) == (Counts{ -1, 1, 2, 103, 111, 100, 0 }));
}

TEST(kept_days_late_steps_of_a_day_that_is_too_old_are_dropped)
{
    KeptDays days = days_up_to(TODAY, 1);
    const KeptDays before = days;
    days.add_steps(TODAY - 7, 5);
    days.add_steps(TODAY + 1, 5);                           /* it is not there yet */
    EXPECT_TRUE(days == before);
    days.add_steps(TODAY - 6, 5);
    EXPECT_TRUE(shown(days, TODAY) == (Counts{ 5, -1, -1, -1, -1, -1, 1 }));
}

TEST(kept_days_of_a_file_are_taken_until_they_are_full_and_once_each)
{
    KeptDays days;
    for (size_t i = 0; i < KeptDays::MOST; i++) EXPECT_TRUE(days.append({ TODAY - static_cast<int32_t>(i), 7 }));
    EXPECT_FALSE(days.append({ TODAY - 100, 7 }));
    EXPECT_EQ(days.today()->day, TODAY);
    EXPECT_FALSE(kept({ { TODAY, 5 } }).append({ TODAY, 9 }));
}

TEST(kept_days_differ_by_day_by_steps_and_by_number)
{
    const KeptDays days = kept({ { TODAY, 5 }, { TODAY - 1, 6 } });
    EXPECT_TRUE(days == kept({ { TODAY, 5 }, { TODAY - 1, 6 } }));
    EXPECT_FALSE(days == kept({ { TODAY, 5 }, { TODAY - 1, 7 } }));
    EXPECT_FALSE(days == kept({ { TODAY, 5 }, { TODAY - 2, 6 } }));
    EXPECT_FALSE(days == kept({ { TODAY, 5 } }));
    EXPECT_FALSE(kept({ { TODAY, 5 } }) == days);
}

/* Lives of 60 days: now and then a day is left out, the clock is put right over midnight, or shows a wrong date for a while,
 * each time another one, and steps are read late. The seven days are always those of somebody who wrote everything down. */
TEST(kept_days_of_many_random_lives_are_those_of_a_diary)
{
    std::mt19937 random(1);
    const auto one_in = [&random](unsigned n) { return random() % n == 0; };
    int differences = 0;
    for (int life = 0; life < 2000; life++) {
        KeptDays days;
        std::map<int32_t, uint32_t> diary;
        for (int32_t today = TODAY; today < TODAY + 60; today++) {
            if (one_in(10)) continue;
            days.turn_to(today);
            diary[today];
            for (int event = 0; event < 4; event++) {
                const uint32_t steps = 1 + random() % 3000;
                const int32_t day = one_in(3) ? today - static_cast<int32_t>(random() % 7) : today;
                days.add_steps(day, steps);
                diary[day] += steps;
            }
            if (one_in(5) && diary.count(today - 1)) {      /* back over midnight and on again */
                days.turn_to(today - 1);
                days.turn_to(today);
            }
            if (one_in(5)) {
                visit(days, one_in(2) ? FAR_AHEAD + 10 * today : LONG_AGO - 10 * (today - TODAY), random() % 2 * 40);
                days.turn_to(today);
            }
            const LastDays shown = days.last_days(today);
            for (int i = 0; i < 7; i++) {
                const auto written = diary.find(today - 6 + i);
                const std::optional<uint32_t> expected = written == diary.end() ? std::nullopt : std::optional<uint32_t>(written->second);
                differences += shown.steps[i] != expected;
            }
        }
    }
    EXPECT_EQ(differences, 0);
}
#endif
