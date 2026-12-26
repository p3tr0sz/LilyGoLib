#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  soak_desk_test.cpp
 * @brief Host tests for SoakDesk: what a request gets, also when the UI thread has time for one job only.
 */
#include "tools/host_test.h"

#include "core/memory/soak_desk.h"

namespace {

struct FakeWatch final : SoakActions, SoakWatch {
    std::string open_app;
    int polling = 0;
    uint32_t settles_after = 15000;

    bool ready_for_tap() override { return true; }
    void open(const std::string &app) override { open_app = app; }
    bool app_is_open() override { return !open_app.empty(); }
    void close(unsigned) override { open_app.clear(); }
    bool memory_at_rest() override { return true; }
    AppRamRow ledger_row(const char *) override { return { "Timer", 3, 0, 0, 3, 0, -500, 0, 0 }; }
    uint32_t settle_ms() override { return settles_after; }
    void set_settle_ms(uint32_t settle_ms) override { settles_after = settle_ms; }
    std::vector<std::string> app_names() override { return { "NFC", "Timer" }; }
    void keep_polling() override { polling++; }
};

struct Bench {
    FakeWatch watch;
    SoakRun run{watch};
    int jobs_left = 1000;            /* that the UI thread will do; then an app is opening and it is busy */
    SoakDesk desk{run, watch, [this](std::function<void()> job) {
        if (jobs_left == 0) return false;
        jobs_left--;
        job();
        return true;
    }};
    SoakStatus status;
};

}  // namespace

TEST(soak_desk_starts_a_run_and_answers_with_its_status)
{
    Bench b;
    EXPECT_TRUE(b.desk.start({ { "Timer", "NFC" }, 2, 300 }, b.status) == SoakReply::kDone);
    EXPECT_TRUE(b.run.running());
    EXPECT_EQ(b.watch.polling, 1);
    EXPECT_TRUE(b.status.state == SoakState::kWaiting);
    EXPECT_EQ(b.status.app, "Timer");
    EXPECT_TRUE(b.status.plan.apps == (std::vector<std::string>{ "Timer", "NFC" }));
    EXPECT_EQ(b.status.plan.times, 2u);
    EXPECT_TRUE(b.status.known == (std::vector<std::string>{ "NFC", "Timer" }));
}

TEST(soak_desk_never_calls_a_run_that_started_busy)
{
    Bench b;
    b.jobs_left = 1;
    EXPECT_TRUE(b.desk.start({ { "Timer" }, 1, 0 }, b.status) == SoakReply::kDone);
    EXPECT_TRUE(b.run.running() && b.status.state == SoakState::kWaiting);
}

TEST(soak_desk_never_calls_a_run_that_stops_busy)
{
    Bench b;
    b.desk.start({ { "Timer" }, 1, 60000 }, b.status);
    b.jobs_left = 1;
    EXPECT_TRUE(b.desk.stop(b.status) == SoakReply::kDone);
    for (uint32_t ms = 0; ms < 5000; ms += 50) b.run.poll(ms);
    b.jobs_left = 1;
    EXPECT_TRUE(b.desk.look(b.status) == SoakReply::kDone);
    EXPECT_TRUE(b.status.state == SoakState::kStopped);
}

TEST(soak_desk_shows_the_results_so_far)
{
    Bench b;
    b.desk.start({ { "Timer" }, 1, 0 }, b.status);
    EXPECT_TRUE(b.status.results.empty());
    for (uint32_t ms = 0; ms < 1000; ms += 50) b.run.poll(ms);
    b.desk.look(b.status);
    EXPECT_TRUE(b.status.state == SoakState::kDone);
    EXPECT_EQ(b.status.results.size(), 1u);
    EXPECT_STREQ(b.status.results[0].app, "Timer");
}

TEST(soak_desk_starts_nothing_while_the_ui_is_busy)
{
    Bench b;
    b.jobs_left = 0;
    EXPECT_TRUE(b.desk.start({ { "Timer" }, 1, 0 }, b.status) == SoakReply::kUiBusy);
    EXPECT_FALSE(b.run.running());
    EXPECT_TRUE(b.desk.stop(b.status) == SoakReply::kUiBusy);
    EXPECT_TRUE(b.desk.look(b.status) == SoakReply::kUiBusy);
    EXPECT_EQ(b.watch.polling, 0);
}

TEST(soak_desk_leaves_a_run_alone_and_tells_which_apps_it_has)
{
    Bench b;
    b.desk.start({ { "Timer" }, 7, 0 }, b.status);
    EXPECT_TRUE(b.desk.start({ { "NFC" }, 1, 0 }, b.status) == SoakReply::kRunning);
    EXPECT_TRUE(b.status.plan.apps == std::vector<std::string>{ "Timer" });
    EXPECT_EQ(b.status.plan.times, 7u);
    EXPECT_EQ(b.watch.polling, 1);
}

TEST(soak_desk_does_not_start_a_plan_with_an_unknown_app)
{
    Bench b;
    EXPECT_TRUE(b.desk.start({ { "Timer", "Tmier" }, 1, 0 }, b.status) == SoakReply::kUnknownApp);
    EXPECT_FALSE(b.run.running());
    EXPECT_EQ(b.watch.polling, 0);
}

TEST(soak_desk_tells_how_long_memory_settles_in_the_run)
{
    Bench b;
    b.desk.start({ { "Timer" }, 1, 0, 5000 }, b.status);
    EXPECT_EQ(b.status.plan.settle_ms.value(), 5000u);
    for (uint32_t ms = 0; ms < 1000; ms += 50) b.run.poll(ms);
    b.desk.start({ { "Timer" }, 1, 0 }, b.status);
    EXPECT_EQ(b.status.plan.settle_ms.value(), 15000u);
}

TEST(soak_desk_that_starts_nothing_leaves_the_settling_as_it_is)
{
    Bench b;
    b.desk.start({ { "Tmier" }, 1, 0, 5000 }, b.status);
    EXPECT_EQ(b.watch.settles_after, 15000u);
    b.desk.start({ { "Timer" }, 1, 0, 5000 }, b.status);
    EXPECT_TRUE(b.desk.start({ { "Timer" }, 1, 0, 200 }, b.status) == SoakReply::kRunning);
    EXPECT_EQ(b.watch.settles_after, 5000u);
    EXPECT_EQ(b.status.plan.settle_ms.value(), 5000u);
}

TEST(soak_desk_before_any_run_is_idle)
{
    Bench b;
    EXPECT_TRUE(b.desk.look(b.status) == SoakReply::kDone);
    EXPECT_TRUE(b.status.state == SoakState::kIdle && b.status.app.empty() && b.status.plan.apps.empty());
}

#endif /* LIFECYCLE_HOST_TEST */
