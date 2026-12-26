#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  soak_on_a_ledger_test.cpp
 * @brief Host tests for SoakRun with a real RamLedger: its results when a run is stopped, started again, or a person
 *        uses the watch as well.
 */
#include "tools/host_test.h"

#include "core/memory/soak_run.h"

#include <map>

namespace {

struct RealLedgerWatch final : SoakActions {
    RamLedger ledger{1000};
    internal_ram_t ram = { 90000, 60000 };
    std::map<std::string, size_t> leaks;
    std::string opened;

    bool ready_for_tap() override { return true; }
    void open(const std::string &app) override
    {
        opened = app;
        ledger.opened(app.c_str(), ram);
        ram.free -= 5000;
    }
    bool app_is_open() override { return !opened.empty(); }
    void close(unsigned) override
    {
        ram.free += 5000;
        ram.free -= leaks[opened];
        opened.clear();
        ledger.closed();
    }
    bool memory_at_rest() override { return ledger.at_rest(); }
    AppRamRow ledger_row(const char *app) override { return ledger.row_of(app); }
    uint32_t settle_ms() override { return ledger.settle_ms(); }
    void set_settle_ms(uint32_t settle_ms) override { ledger.set_settle_ms(settle_ms); }
};

struct Bench {
    RealLedgerWatch watch;
    SoakRun run{watch};
    uint32_t now_ms = 0;

    Bench() { poll_for(1500); }            /* start-up has settled */
    void poll_for(uint32_t ms)
    {
        for (const uint32_t end = now_ms + ms; now_ms < end; now_ms += 50) {
            if (watch.ledger.settles_now(now_ms)) watch.ledger.settled(watch.ram);
            run.poll(now_ms);
        }
    }
};

}  // namespace

TEST(soak_with_a_person_in_between_judges_only_its_own_rounds)
{
    Bench b;
    b.watch.leaks = { { "Mic", 9000 }, { "Timer", 2000 } };
    b.run.start({ { "NFC", "Timer" }, 3, 200 });
    b.poll_for(50);
    while (b.watch.app_is_open()) b.poll_for(50);
    b.watch.open("Mic");                                 /* a person, while NFC settles */
    b.poll_for(60000);
    EXPECT_TRUE(b.run.state() == SoakState::kDone);
    EXPECT_EQ(b.run.results().size(), 2u);
    const AppRamRow nfc = b.run.results()[0], timer = b.run.results()[1];
    EXPECT_TRUE(nfc.opens == 3 && nfc.counted == 2 && nfc.worst_free == 0);
    EXPECT_TRUE(timer.opens == 3 && timer.counted == 3 && timer.worst_free == -2000);
}

TEST(soak_started_again_at_once_does_all_its_rounds_and_leaves_out_the_one_before)
{
    Bench b;
    b.watch.leaks = { { "NFC", 3000 } };
    b.run.start({ { "NFC" }, 5, 100 });
    b.poll_for(300);
    b.run.stop();
    b.poll_for(200);
    EXPECT_TRUE(b.run.state() == SoakState::kStopped);
    EXPECT_FALSE(b.watch.ledger.at_rest());              /* the change of the stopped round is still to come */
    b.watch.leaks["NFC"] = 0;
    b.run.start({ { "NFC" }, 2, 100 });
    b.poll_for(20000);
    EXPECT_TRUE(b.run.state() == SoakState::kDone);
    const AppRamRow nfc = b.run.results()[0];
    EXPECT_TRUE(nfc.opens == 2 && nfc.counted == 2 && nfc.worst_free == 0);
}

TEST(soak_with_a_shorter_settling_is_done_sooner_and_counts_every_round)
{
    Bench b;
    b.watch.leaks = { { "NFC", 700 } };
    b.run.start({ { "NFC" }, 5, 100, 200 });
    b.poll_for(3000);                                    /* with the usual 1000 ms it takes more than 5000 */
    EXPECT_TRUE(b.run.state() == SoakState::kDone);
    EXPECT_TRUE(b.run.results()[0].counted == 5 && b.run.results()[0].worst_free == -700);

    b.watch.open("Timer");                               /* a person: settles as long as ever */
    b.watch.close(0);
    b.poll_for(900);
    EXPECT_FALSE(b.watch.ledger.at_rest());
    b.poll_for(300);
    EXPECT_TRUE(b.watch.ledger.at_rest());
}

TEST(soak_with_an_app_twice_in_the_plan_has_one_result_for_it)
{
    Bench b;
    b.run.start({ { "NFC", "Timer", "NFC" }, 2, 100 });
    b.poll_for(30000);
    EXPECT_TRUE(b.run.state() == SoakState::kDone);
    EXPECT_EQ(b.run.results().size(), 2u);
    EXPECT_EQ(b.run.results()[0].counted, 4u);
}

#endif /* LIFECYCLE_HOST_TEST */
