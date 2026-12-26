#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  soak_results_test.cpp
 * @brief Host tests for SoakResults: a run's own rounds, taken out of a ledger that counts since the watch started.
 */
#include "tools/host_test.h"

#include "allocation_control.h"
#include "core/memory/soak_results.h"

#include <cstdint>
#include <string>

namespace {

AppRamRow row_named(const std::string &app)
{
    AppRamRow row = {};
    snprintf(row.app, sizeof(row.app), "%s", app.c_str());
    return row;
}

/* What the ledger does when an app opens and closes, and its change counts. */
AppRamRow opened_and_counted(AppRamRow row, int32_t free, int32_t largest)
{
    row.opens++;
    add_change(row, free, largest);
    return row;
}

/* A round of an app that the ledger has not seen before. */
void first_round(SoakResults &results, const std::string &app, int32_t free = 0)
{
    results.round_begins(row_named(app));
    results.round_over(opened_and_counted(row_named(app), free, free));
}

}  // namespace

TEST(soak_results_are_empty_before_the_first_round)
{
    SoakResults results;
    EXPECT_TRUE(results.rows().empty());
    EXPECT_STREQ(results.open_round(), "");
    results.begin(0);
    EXPECT_TRUE(results.rows().empty());
    EXPECT_STREQ(results.open_round(), "");
}

TEST(soak_results_have_no_row_for_a_round_that_is_not_over)
{
    SoakResults results;
    results.begin(1);
    results.round_begins(row_named("NFC"));
    EXPECT_STREQ(results.open_round(), "NFC");
    EXPECT_TRUE(results.rows().empty());
}

TEST(soak_results_leave_out_what_the_ledger_had_before_the_round)
{
    const AppRamRow before = { "NFC", 7, 1, 3, 5, -4000, -9000, 0, -8000 };
    AppRamRow after = opened_and_counted(before, -100, -200);
    after.failures += 2;
    SoakResults results;
    results.begin(1);
    results.round_begins(before);
    results.round_over(after);
    EXPECT_EQ(results.rows().size(), 1u);
    const AppRamRow nfc = results.rows()[0];
    EXPECT_STREQ(nfc.app, "NFC");
    EXPECT_TRUE(nfc.opens == 1 && nfc.refusals == 0 && nfc.failures == 2 && nfc.counted == 1);
    EXPECT_TRUE(nfc.last_free == -100 && nfc.worst_free == -100);
    EXPECT_TRUE(nfc.last_largest == -200 && nfc.worst_largest == -200);
}

TEST(soak_results_add_up_rounds_and_keep_the_worst_of_each_figure)
{
    SoakResults results;
    results.begin(1);
    AppRamRow ledger = row_named("NFC");
    const int32_t changes[][2] = { { -10, -500 }, { -300, 0 }, { 20, -40 } };
    for (const auto &change : changes) {
        results.round_begins(ledger);
        ledger = opened_and_counted(ledger, change[0], change[1]);
        ledger.failures++;
        results.round_over(ledger);
    }
    const AppRamRow nfc = results.rows()[0];
    EXPECT_TRUE(nfc.opens == 3 && nfc.counted == 3 && nfc.failures == 3);
    EXPECT_TRUE(nfc.last_free == 20 && nfc.worst_free == -300);
    EXPECT_TRUE(nfc.last_largest == -40 && nfc.worst_largest == -500);
}

TEST(soak_results_say_so_when_every_round_gave_memory_back)
{
    SoakResults results;
    results.begin(1);
    first_round(results, "NFC", 50);
    EXPECT_EQ(results.rows()[0].worst_free, 50);
    EXPECT_EQ(results.rows()[0].worst_largest, 50);
}

TEST(soak_results_show_no_change_for_a_round_the_ledger_did_not_count)
{
    const AppRamRow before = { "BLE Scanner", 4, 0, 0, 4, -4000, -4000, -5000, -5000 };
    AppRamRow after = before;
    after.opens++;
    after.refusals++;
    SoakResults results;
    results.begin(1);
    results.round_begins(before);
    results.round_over(after);
    const AppRamRow ble = results.rows()[0];
    EXPECT_TRUE(ble.opens == 1 && ble.refusals == 1 && ble.counted == 0);
    EXPECT_TRUE(ble.last_free == 0 && ble.worst_free == 0 && ble.last_largest == 0 && ble.worst_largest == 0);
}

TEST(soak_results_keep_the_order_in_which_the_apps_came_first)
{
    SoakResults results;
    results.begin(2);
    for (const char *app : { "Timer", "NFC", "Timer" }) first_round(results, app);
    EXPECT_EQ(results.rows().size(), 2u);
    EXPECT_STREQ(results.rows()[0].app, "Timer");
    EXPECT_EQ(results.rows()[0].opens, 2u);
    EXPECT_STREQ(results.rows()[1].app, "NFC");
    EXPECT_EQ(results.rows()[1].opens, 1u);
}

TEST(soak_results_tell_the_longest_names_apart_by_their_last_letter)
{
    const std::string start(sizeof(AppRamRow::app) - 2, 'x'), a = start + "a", b = start + "b";
    SoakResults results;
    results.begin(2);
    first_round(results, a);
    first_round(results, b);
    EXPECT_EQ(results.rows().size(), 2u);
    EXPECT_STREQ(results.rows()[0].app, a.c_str());
    EXPECT_STREQ(results.rows()[1].app, b.c_str());
}

TEST(soak_results_have_room_for_more_apps_than_announced)
{
    SoakResults results;
    results.begin(1);
    first_round(results, "NFC", -1);
    first_round(results, "Timer", -2);
    EXPECT_EQ(results.rows().size(), 2u);
    EXPECT_EQ(results.rows()[0].last_free, -1);
    EXPECT_EQ(results.rows()[1].last_free, -2);
}

TEST(soak_results_count_on_when_the_counters_of_the_ledger_start_again_at_0)
{
    AppRamRow before = row_named("NFC");
    before.opens = before.refusals = before.failures = before.counted = UINT32_MAX;
    AppRamRow after = before;
    after.opens = after.failures = 1;
    after.refusals = after.counted = 0;
    after.last_free = after.last_largest = INT32_MIN;
    SoakResults results;
    results.begin(1);
    results.round_begins(before);
    results.round_over(after);
    const AppRamRow nfc = results.rows()[0];
    EXPECT_TRUE(nfc.opens == 2 && nfc.failures == 2 && nfc.refusals == 1 && nfc.counted == 1);
    EXPECT_TRUE(nfc.worst_free == INT32_MIN && nfc.worst_largest == INT32_MIN);
}

TEST(soak_results_forget_the_run_before_and_its_open_round)
{
    SoakResults results;
    results.begin(1);
    first_round(results, "NFC", -300);
    results.round_begins(row_named("NFC"));
    results.begin(1);
    EXPECT_TRUE(results.rows().empty());
    EXPECT_STREQ(results.open_round(), "");
    first_round(results, "NFC", -10);
    EXPECT_EQ(results.rows().size(), 1u);
    EXPECT_EQ(results.rows()[0].opens, 1u);
    EXPECT_EQ(results.rows()[0].worst_free, -10);
}

TEST(soak_results_take_no_memory_during_the_rounds)
{
    SoakResults results;
    results.begin(2);
    const NoMemory none;
    for (const char *app : { "NFC", "Timer", "NFC" }) {
        AppRamRow row = {};
        snprintf(row.app, sizeof(row.app), "%s", app);
        results.round_begins(row);
        EXPECT_STREQ(results.open_round(), app);
        row.opens = 1;
        results.round_over(row);
        EXPECT_STREQ(results.open_round(), "");
    }
    EXPECT_EQ(results.rows().size(), 2u);
    EXPECT_EQ(results.rows()[0].opens, 2u);
    EXPECT_FALSE(none.would_restart());
}

#endif /* LIFECYCLE_HOST_TEST */
