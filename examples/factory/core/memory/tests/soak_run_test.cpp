#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  soak_run_test.cpp
 * @brief Host tests for SoakRun: the order of opening and closing, refusals, apps that do not close, results.
 */
#include "tools/host_test.h"

#include "core/memory/soak_run.h"

#include <map>

namespace {

/* A watch whose apps close on the swipe number `closes_on` and whose memory rests `settle_polls` later. Its ledger
 * has the change of a close, `leaves`, only then. */
struct FakeWatch final : SoakActions {
    std::string open_app;
    std::vector<std::string> log;
    std::string refuses;
    bool awake = true;
    unsigned closes_on = 0;
    int settle_polls = 0;
    int settling = 0;
    std::map<std::string, AppRamRow> ledger;
    int32_t leaves = 0;
    std::string settling_app;
    uint32_t settles_after = 15000;       /* only noted: settle_polls says how long it takes */

    AppRamRow ledger_row(const char *app) override
    {
        AppRamRow &row = ledger[app];
        snprintf(row.app, sizeof(row.app), "%s", app);
        return row;
    }
    uint32_t settle_ms() override { return settles_after; }
    void set_settle_ms(uint32_t settle_ms) override { settles_after = settle_ms; }
    bool ready_for_tap() override { return awake; }
    void open(const std::string &app) override
    {
        ledger[app].opens++;
        if (app == refuses) ledger[app].refusals++;
        log.push_back("open " + app);
        if (settling > 0) log.push_back("too early");
        if (app != refuses) open_app = app;
        else settling = settle_polls;
    }
    bool app_is_open() override { return !open_app.empty(); }
    void close(unsigned attempt) override
    {
        if (attempt < closes_on) return;
        log.push_back("close " + open_app);
        settling_app = open_app;
        open_app.clear();
        settling = settle_polls;
    }
    bool memory_at_rest() override
    {
        if (!open_app.empty() || settling > 0) return false;
        if (!settling_app.empty()) add_change(ledger[settling_app], leaves, 2 * leaves);
        settling_app.clear();
        return true;
    }
};

struct Bench {
    FakeWatch watch;
    SoakRun run{watch};
    uint32_t now_ms = 0;

    void poll_for(uint32_t ms)
    {
        for (const uint32_t end = now_ms + ms; now_ms < end; now_ms += 50) {
            if (watch.settling > 0) watch.settling--;
            run.poll(now_ms);
        }
    }
};

}  // namespace

TEST(soak_finishes_one_app_before_the_next_and_waits_for_memory_each_time)
{
    Bench b;
    b.watch.settle_polls = 20;
    b.run.start({ { "NFC", "Timer" }, 2, 300 });
    b.poll_for(20000);
    const std::vector<std::string> expected = { "open NFC", "close NFC", "open NFC", "close NFC",
                                                "open Timer", "close Timer", "open Timer", "close Timer" };
    EXPECT_TRUE(b.watch.log == expected);
    EXPECT_TRUE(b.run.state() == SoakState::kDone);
    EXPECT_FALSE(b.run.running());
    EXPECT_EQ(b.run.apps_done(), 2u);
    EXPECT_EQ(b.run.not_opened(), 0u);
}

TEST(soak_is_not_done_before_the_last_close_has_been_counted)
{
    Bench b;
    b.watch.settle_polls = 40;
    b.run.start({ { "NFC" }, 1, 0 });
    b.poll_for(500);
    EXPECT_EQ(b.watch.log.size(), 2u);
    EXPECT_TRUE(b.run.state() == SoakState::kWaiting);
    b.poll_for(2500);
    EXPECT_TRUE(b.run.state() == SoakState::kDone);
}

TEST(soak_holds_the_app_open_as_long_as_asked)
{
    Bench b;
    b.run.start({ { "NFC" }, 1, 2000 });
    b.poll_for(1950);
    EXPECT_STREQ(b.watch.open_app.c_str(), "NFC");
    b.poll_for(300);
    EXPECT_STREQ(b.watch.open_app.c_str(), "");
}

TEST(soak_waits_for_a_screen_that_takes_taps)
{
    Bench b;
    b.watch.awake = false;
    b.run.start({ { "NFC" }, 1, 0 });
    b.poll_for(1000);
    EXPECT_TRUE(b.watch.log.empty());
    b.watch.awake = true;
    b.poll_for(1000);
    EXPECT_TRUE(b.run.state() == SoakState::kDone);
}

TEST(soak_goes_on_after_a_refused_app)
{
    Bench b;
    b.watch.refuses = "BLE Scanner";
    b.run.start({ { "BLE Scanner", "Timer" }, 3, 0 });
    b.poll_for(5000);
    EXPECT_TRUE(b.run.state() == SoakState::kDone);
    EXPECT_EQ(b.run.not_opened(), 3u);
    EXPECT_STREQ(b.watch.log.back().c_str(), "close Timer");
}

TEST(soak_swipes_again_when_an_app_keeps_the_first_swipe)
{
    Bench b;
    b.watch.closes_on = 2;
    b.run.start({ { "Terminal" }, 1, 0 });
    b.poll_for(5000);
    EXPECT_TRUE(b.run.state() == SoakState::kDone);
}

TEST(soak_stops_at_an_app_that_never_closes_and_names_it)
{
    Bench b;
    b.watch.closes_on = 1000;
    b.run.start({ { "Mic", "Timer" }, 1, 0 });
    b.poll_for(SoakRun::kCloseRetryMs * (SoakRun::kCloseAttempts + 1));
    EXPECT_TRUE(b.run.state() == SoakState::kStuck);
    EXPECT_FALSE(b.run.running());
    EXPECT_STREQ(b.run.app(), "Mic");
    EXPECT_EQ(b.watch.log.size(), 1u);
}

TEST(soak_first_closes_an_app_that_was_left_open)
{
    Bench b;
    b.watch.open_app = "Settings";
    b.run.start({ { "Timer" }, 1, 0 });
    b.poll_for(2000);
    const std::vector<std::string> expected = { "close Settings", "open Timer", "close Timer" };
    EXPECT_TRUE(b.watch.log == expected);
}

TEST(soak_without_apps_is_done_at_once)
{
    Bench b;
    EXPECT_TRUE(b.run.state() == SoakState::kIdle);
    b.run.start({ {}, 20, 0 });
    EXPECT_TRUE(b.run.state() == SoakState::kDone);
    EXPECT_STREQ(b.run.app(), "");
}

TEST(soak_of_no_rounds_opens_nothing)
{
    Bench b;
    EXPECT_TRUE(b.run.start({ { "NFC" }, 0, 0 }));
    b.poll_for(1000);
    EXPECT_TRUE(b.run.state() == SoakState::kDone);
    EXPECT_TRUE(b.watch.log.empty());
}

TEST(soak_stopped_halfway_closes_the_open_app_and_opens_no_other)
{
    Bench b;
    b.run.start({ { "NFC", "Timer" }, 5, 60000 });
    b.poll_for(500);
    b.run.stop();
    EXPECT_TRUE(b.run.running());
    b.poll_for(500);
    EXPECT_TRUE(b.run.state() == SoakState::kStopped);
    const std::vector<std::string> expected = { "open NFC", "close NFC" };
    EXPECT_TRUE(b.watch.log == expected);
}

TEST(soak_stop_before_a_start_does_not_stop_the_next_run)
{
    Bench b;
    b.run.stop();
    EXPECT_TRUE(b.run.state() == SoakState::kIdle);
    b.run.start({ { "NFC" }, 1, 0 });
    b.poll_for(1000);
    EXPECT_TRUE(b.run.state() == SoakState::kDone);
}

TEST(soak_started_twice_goes_on_with_the_first_plan)
{
    Bench b;
    EXPECT_TRUE(b.run.start({ { "NFC" }, 1, 300 }));
    b.poll_for(200);
    EXPECT_FALSE(b.run.start({ { "Timer" }, 1, 0 }));
    b.poll_for(1000);
    const std::vector<std::string> expected = { "open NFC", "close NFC" };
    EXPECT_TRUE(b.watch.log == expected);
    EXPECT_TRUE(b.run.start({ { "Timer" }, 1, 0 }));       /* done: a new one may begin */
    b.poll_for(1000);
    EXPECT_STREQ(b.watch.log.back().c_str(), "close Timer");
}

TEST(soak_started_after_a_stopped_run_goes_to_its_end_and_counts_anew)
{
    Bench b;
    b.watch.refuses = "NFC";
    b.run.start({ { "NFC", "Timer" }, 1, 60000 });
    b.poll_for(500);
    b.run.stop();
    b.poll_for(500);
    EXPECT_TRUE(b.run.state() == SoakState::kStopped);
    EXPECT_EQ(b.run.not_opened(), 1u);
    b.run.start({ { "Timer" }, 1, 0 });
    b.poll_for(1000);
    EXPECT_TRUE(b.run.state() == SoakState::kDone);
    EXPECT_EQ(b.run.not_opened(), 0u);
}

TEST(soak_sets_how_long_memory_settles_for_the_run_only)
{
    Bench b;
    b.run.start({ { "NFC" }, 1, 1000, 5000 });
    EXPECT_EQ(b.watch.settles_after, 5000u);
    b.poll_for(500);
    EXPECT_EQ(b.watch.settles_after, 5000u);
    b.poll_for(3000);
    EXPECT_TRUE(b.run.state() == SoakState::kDone);
    EXPECT_EQ(b.watch.settles_after, 15000u);
}

TEST(soak_that_is_stopped_or_stuck_gives_the_usual_settling_back)
{
    Bench stopped;
    stopped.run.start({ { "NFC" }, 5, 60000, 0 });
    stopped.poll_for(500);
    EXPECT_EQ(stopped.watch.settles_after, 0u);
    stopped.run.stop();
    stopped.poll_for(500);
    EXPECT_TRUE(stopped.run.state() == SoakState::kStopped);
    EXPECT_EQ(stopped.watch.settles_after, 15000u);

    Bench stuck;
    stuck.watch.closes_on = 1000;
    stuck.run.start({ { "Mic" }, 1, 0, 5000 });
    stuck.poll_for(SoakRun::kCloseRetryMs * (SoakRun::kCloseAttempts + 1));
    EXPECT_TRUE(stuck.run.state() == SoakState::kStuck);
    EXPECT_EQ(stuck.watch.settles_after, 15000u);
}

TEST(soak_that_opens_nothing_leaves_the_settling_as_it_is)
{
    Bench b;
    b.run.start({ { "NFC" }, 0, 0, 5000 });
    EXPECT_EQ(b.watch.settles_after, 15000u);
    b.poll_for(500);
    EXPECT_EQ(b.watch.settles_after, 15000u);
}

TEST(soak_that_has_ended_no_longer_touches_the_settling)
{
    Bench b;
    b.run.start({ { "NFC" }, 1, 0, 5000 });
    b.poll_for(1000);
    b.watch.settles_after = 300;
    b.poll_for(1000);
    EXPECT_EQ(b.watch.settles_after, 300u);
}

TEST(soak_results_are_of_this_run_alone)
{
    Bench b;
    b.watch.settle_polls = 10;
    b.watch.ledger["NFC"] = { "", 7, 1, 3, 5, -4000, -9000, 0, -8000 };      /* what a person did before */
    b.watch.leaves = -100;
    b.run.start({ { "NFC", "Timer" }, 2, 0 });
    b.poll_for(10000);
    EXPECT_TRUE(b.run.state() == SoakState::kDone);
    EXPECT_EQ(b.run.results().size(), 2u);
    const AppRamRow nfc = b.run.results()[0];
    EXPECT_STREQ(nfc.app, "NFC");
    EXPECT_TRUE(nfc.opens == 2 && nfc.counted == 2 && nfc.refusals == 0 && nfc.failures == 0);
    EXPECT_TRUE(nfc.last_free == -100 && nfc.worst_free == -100 && nfc.last_largest == -200 && nfc.worst_largest == -200);
    EXPECT_STREQ(b.run.results()[1].app, "Timer");

    b.watch.leaves = 50;
    b.run.start({ { "NFC" }, 1, 0 });
    EXPECT_TRUE(b.run.results().empty());
    b.poll_for(10000);
    EXPECT_EQ(b.run.results().size(), 1u);
    EXPECT_EQ(b.run.results()[0].opens, 1u);
    EXPECT_EQ(b.run.results()[0].worst_free, 50);
}

TEST(soak_results_keep_the_worst_round_and_the_failures_of_each_app)
{
    Bench b;
    b.watch.settle_polls = 10;
    b.watch.leaves = -300;
    b.run.start({ { "NFC" }, 2, 300 });
    b.poll_for(200);
    b.watch.ledger["NFC"].failures += 4;
    while (b.watch.ledger["NFC"].counted == 0) b.poll_for(50);
    b.watch.leaves = -10;
    b.poll_for(10000);
    const AppRamRow nfc = b.run.results()[0];
    EXPECT_TRUE(nfc.counted == 2 && nfc.worst_free == -300 && nfc.last_free == -10 && nfc.failures == 4);
}

TEST(soak_results_show_what_was_refused_and_what_was_never_counted)
{
    Bench b;
    b.watch.refuses = "BLE Scanner";
    b.run.start({ { "BLE Scanner", "Timer" }, 2, 60000 });
    b.poll_for(1000);
    b.run.stop();
    b.poll_for(1000);
    EXPECT_TRUE(b.run.state() == SoakState::kStopped);
    EXPECT_EQ(b.run.results().size(), 2u);
    const AppRamRow ble = b.run.results()[0], timer = b.run.results()[1];
    EXPECT_TRUE(ble.opens == 2 && ble.refusals == 2 && ble.counted == 0 && ble.worst_free == 0);
    EXPECT_TRUE(timer.opens == 1 && timer.counted == 0);
}

TEST(soak_results_have_the_app_that_never_closed)
{
    Bench b;
    b.watch.closes_on = 1000;
    b.run.start({ { "Mic" }, 1, 0 });
    b.poll_for(SoakRun::kCloseRetryMs * (SoakRun::kCloseAttempts + 1));
    EXPECT_TRUE(b.run.state() == SoakState::kStuck);
    EXPECT_EQ(b.run.results().size(), 1u);
    EXPECT_EQ(b.run.results()[0].opens, 1u);
}

#endif /* LIFECYCLE_HOST_TEST */
