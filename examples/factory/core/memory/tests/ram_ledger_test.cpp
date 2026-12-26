#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  ram_ledger_test.cpp
 * @brief Host tests for RamLedger: which closes are counted, and what is kept per app.
 */
#include "tools/host_test.h"

#include "allocation_control.h"
#include "core/memory/ram_ledger.h"
#include "core/lifecycle/tests/fake_platform.h"

#include <cstdint>
#include <string>

static constexpr uint32_t kSettleMs = 1000;

namespace {

/* A ledger with a clock, already past the quiet time of start-up. */
struct Bench {
    RamLedger ledger{kSettleMs};
    uint32_t now_ms = 0;

    Bench() { wait(kSettleMs, { 0, 0 }); }

    void wait(uint32_t ms, internal_ram_t ram)
    {
        if (ledger.settles_now(now_ms)) ledger.settled(ram);
        now_ms += ms;
        if (ledger.settles_now(now_ms)) ledger.settled(ram);
    }
    void run(const char *app, internal_ram_t before, internal_ram_t after)
    {
        ledger.opened(app, before);
        now_ms += 500;
        ledger.closed();
        wait(kSettleMs, after);
    }
};

}  // namespace

TEST(ledger_counts_what_did_not_come_back_once_settled)
{
    Bench b;
    b.ledger.opened("NFC", { 50000, 30000 });
    b.ledger.closed();
    b.wait(kSettleMs - 1, { 20000, 10000 });              /* Wi-Fi still coming back */
    EXPECT_EQ(b.ledger.rows()[0].counted, 0u);
    b.wait(1, { 49000, 29500 });
    const AppRamRow &row = b.ledger.rows()[0];
    EXPECT_STREQ(row.app, "NFC");
    EXPECT_EQ(row.opens, 1u);
    EXPECT_EQ(row.counted, 1u);
    EXPECT_EQ(row.last_free, -1000);
    EXPECT_EQ(row.last_largest, -500);
    EXPECT_TRUE(b.ledger.at_rest());
}

TEST(ledger_keeps_the_worst_and_the_last_change_apart)
{
    Bench b;
    b.run("NFC", { 50000, 30000 }, { 50200, 30000 });
    b.run("NFC", { 50000, 30000 }, { 47000, 30000 });
    b.run("NFC", { 47000, 30000 }, { 46900, 22000 });
    const AppRamRow &row = b.ledger.rows()[0];
    EXPECT_EQ(b.ledger.rows().size(), 1u);
    EXPECT_EQ(row.counted, 3u);
    EXPECT_EQ(row.last_free, -100);
    EXPECT_EQ(row.worst_free, -3000);
    EXPECT_EQ(row.last_largest, -8000);
    EXPECT_EQ(row.worst_largest, -8000);
}

TEST(ledger_takes_the_first_change_for_the_worst_even_when_more_is_there_than_before)
{
    Bench b;
    b.run("NFC", { 50000, 30000 }, { 50200, 30500 });
    EXPECT_EQ(b.ledger.rows()[0].worst_free, 200);
    EXPECT_EQ(b.ledger.rows()[0].worst_largest, 500);
}

TEST(ledger_ignores_a_close_interrupted_by_the_next_open_and_that_open_too)
{
    Bench b;
    b.ledger.opened("A", { 50000, 30000 });
    b.ledger.closed();
    b.wait(kSettleMs / 2, { 30000, 30000 });
    b.run("B", { 30000, 30000 }, { 50000, 30000 });
    EXPECT_EQ(b.ledger.rows()[0].counted, 0u);
    EXPECT_EQ(b.ledger.rows()[1].opens, 1u);
    EXPECT_EQ(b.ledger.rows()[1].counted, 0u);

    b.run("A", { 50000, 30000 }, { 49990, 30000 });       /* and the one after is good again */
    EXPECT_EQ(b.ledger.rows()[0].counted, 1u);
    EXPECT_EQ(b.ledger.rows()[0].last_free, -10);
}

TEST(ledger_does_not_count_an_app_opened_while_start_up_settles)
{
    RamLedger ledger(kSettleMs);
    EXPECT_FALSE(ledger.at_rest());
    EXPECT_FALSE(ledger.settles_now(0));
    ledger.opened("Timer", { 90000, 70000 });
    ledger.closed();
    EXPECT_FALSE(ledger.settles_now(10));
    EXPECT_FALSE(ledger.settles_now(10 + kSettleMs));     /* over, with nothing to count */
    EXPECT_TRUE(ledger.at_rest());
    EXPECT_EQ(ledger.rows()[0].counted, 0u);
}

TEST(ledger_counts_a_refusal_but_no_change_for_it)
{
    Bench b;
    b.ledger.opened("BLE Scanner", { 30000, 10000 });
    b.ledger.refused();
    b.wait(kSettleMs, { 20000, 10000 });
    const AppRamRow &row = b.ledger.rows()[0];
    EXPECT_EQ(row.opens, 1u);
    EXPECT_EQ(row.refusals, 1u);
    EXPECT_EQ(row.counted, 0u);
    b.ledger.refused();                                   /* nothing is open any more */
    EXPECT_EQ(b.ledger.rows()[0].refusals, 1u);
}

TEST(ledger_does_not_settle_while_an_app_is_open)
{
    Bench b;
    b.ledger.opened("NFC", { 50000, 30000 });
    b.wait(100 * kSettleMs, { 10, 10 });
    EXPECT_FALSE(b.ledger.at_rest());
    EXPECT_EQ(b.ledger.rows()[0].counted, 0u);
}

TEST(ledger_settles_across_the_clock_wrapping_around)
{
    Bench b;
    b.now_ms = UINT32_MAX - 10;
    b.run("NFC", { 50000, 30000 }, { 49000, 30000 });
    EXPECT_EQ(b.ledger.rows()[0].counted, 1u);
}

TEST(ledger_puts_failures_on_the_app_that_was_open)
{
    Bench b;
    b.ledger.failed("NFC");
    b.ledger.failed("NFC");
    b.ledger.failed("");
    b.ledger.failed(nullptr);
    EXPECT_EQ(b.ledger.rows().size(), 1u);
    EXPECT_EQ(b.ledger.rows()[0].failures, 2u);
}

TEST(ledger_knows_an_app_with_a_very_long_name_again)
{
    Bench b;
    const char *const name = "An app name far longer than any watch screen could ever show";
    b.run(name, { 100, 100 }, { 100, 100 });
    b.run(name, { 100, 100 }, { 100, 100 });
    EXPECT_EQ(b.ledger.rows().size(), 1u);
    EXPECT_EQ(b.ledger.rows()[0].counted, 2u);
}

TEST(ledger_ignores_a_close_without_an_open_and_a_second_close)
{
    Bench b;
    b.ledger.closed();
    EXPECT_TRUE(b.ledger.at_rest());
    EXPECT_TRUE(b.ledger.rows().empty());
    b.run("NFC", { 50000, 30000 }, { 49000, 30000 });
    b.ledger.closed();
    b.wait(2 * kSettleMs, { 10, 10 });
    EXPECT_EQ(b.ledger.rows()[0].counted, 1u);
    EXPECT_EQ(b.ledger.rows()[0].last_free, -1000);
}

TEST(ledger_counts_neither_app_when_one_replaces_the_other_without_a_close)
{
    Bench b;
    b.ledger.opened("A", { 50000, 30000 });
    b.ledger.opened("B", { 40000, 30000 });
    b.ledger.closed();
    b.wait(kSettleMs, { 50000, 30000 });
    EXPECT_EQ(b.ledger.rows()[0].opens, 1u);
    EXPECT_EQ(b.ledger.rows()[0].counted, 0u);
    EXPECT_EQ(b.ledger.rows()[1].opens, 1u);
    EXPECT_EQ(b.ledger.rows()[1].counted, 0u);
}

TEST(ledger_opened_twice_without_a_close_is_two_opens_and_no_change)
{
    Bench b;
    b.ledger.opened("A", { 50000, 30000 });
    b.ledger.opened("A", { 40000, 30000 });
    b.ledger.closed();
    b.wait(kSettleMs, { 50000, 30000 });
    EXPECT_EQ(b.ledger.rows()[0].opens, 2u);
    EXPECT_EQ(b.ledger.rows()[0].counted, 0u);
}

TEST(ledger_has_a_row_for_every_one_of_many_apps)
{
    Bench b;
    for (int i = 0; i < 300; i++) {
        b.run(("app " + std::to_string(i)).c_str(), { 50000, 30000 }, { (size_t)(50000 - i), 30000 });
    }
    EXPECT_EQ(b.ledger.rows().size(), 300u);
    EXPECT_STREQ(b.ledger.rows()[299].app, "app 299");
    EXPECT_EQ(b.ledger.rows()[299].last_free, -299);
}

TEST(ledger_without_memory_for_a_row_leaves_the_other_rows_alone)
{
    Bench b;
    b.run("A", { 50000, 30000 }, { 50000, 30000 });
    {
        const NoMemory none;
        b.ledger.opened("B", { 50000, 30000 });
        b.ledger.failed("B");
        b.ledger.refused();
        EXPECT_FALSE(none.would_restart());
    }
    b.wait(kSettleMs, { 100, 100 });
    EXPECT_TRUE(b.ledger.at_rest());
    EXPECT_EQ(b.ledger.rows().size(), 1u);
    EXPECT_EQ(b.ledger.rows()[0].refusals, 0u);
    EXPECT_EQ(b.ledger.rows()[0].counted, 1u);
}

TEST(ledger_gives_the_row_of_one_app)
{
    Bench b;
    const std::string long_name(40, 'x');
    b.run(long_name.c_str(), { 50000, 30000 }, { 49000, 30000 });
    EXPECT_EQ(b.ledger.row_of(long_name.c_str()).last_free, -1000);
    const AppRamRow none = b.ledger.row_of("NFC");
    EXPECT_STREQ(none.app, "NFC");
    EXPECT_TRUE(none.opens == 0 && none.counted == 0 && none.worst_free == 0);
    EXPECT_EQ(b.ledger.rows().size(), 1u);
}

TEST(ledger_adds_a_row_only_when_the_list_has_room_to_double)
{
    constexpr size_t kRows = 8;                          /* and room for no more */
    constexpr size_t kRoom = 2 * (kRows + 1) * sizeof(AppRamRow);
    Bench b;
    for (size_t i = 0; i < kRows; i++) b.ledger.opened(("app " + std::to_string(i)).c_str(), { 50000, 30000 });
    test_platform_set_room(HeapToAsk::kAny, kRoom - 1);
    b.ledger.opened("one more", { 50000, 30000 });
    EXPECT_EQ(b.ledger.rows().size(), kRows);
    test_platform_set_room(HeapToAsk::kAny, kRoom);
    const PeakMemory peak;
    b.ledger.opened("one more", { 50000, 30000 });
    EXPECT_EQ(b.ledger.rows().size(), kRows + 1);
    EXPECT_TRUE(peak.so_far() <= kRoom);
    test_platform_set_room(HeapToAsk::kAny, SIZE_MAX);
}

TEST(ledger_waits_again_when_the_clock_jumps_back)
{
    Bench b;
    b.now_ms = 100000;
    b.ledger.opened("NFC", { 50000, 30000 });
    b.ledger.closed();
    EXPECT_FALSE(b.ledger.settles_now(100000));
    EXPECT_FALSE(b.ledger.settles_now(5000));
    EXPECT_FALSE(b.ledger.settles_now(5000 + kSettleMs - 1));
    EXPECT_TRUE(b.ledger.settles_now(5000 + kSettleMs));
}

TEST(ledger_without_a_quiet_time_counts_at_once)
{
    RamLedger ledger(0);
    EXPECT_FALSE(ledger.settles_now(0));
    ledger.opened("NFC", { 100, 100 });
    ledger.closed();
    EXPECT_TRUE(ledger.settles_now(0));
}

#endif /* LIFECYCLE_HOST_TEST */
