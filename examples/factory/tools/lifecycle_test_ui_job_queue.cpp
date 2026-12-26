#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  lifecycle_test_ui_job_queue.cpp
 * @brief Host tests for ui_job_queue, with a real "UI thread": a call that times out is taken back
 *        and never runs (so it can't write to a returned frame); a run still runs late; a job
 *        already started is waited for.
 */
#include "host_test.h"

#include "../lifecycle/ui_job_queue.h"

#include <atomic>
#include <chrono>
#include <memory>
#include <string>
#include <thread>

namespace {

const uint32_t LONG_MS = 20000;          /* far longer than any test takes */
/* Real time, because nothing tells that a thread has fallen asleep. */
constexpr std::chrono::milliseconds UNTIL_THEY_SLEEP(50);

bool took_long(std::chrono::steady_clock::time_point since)
{
    return std::chrono::steady_clock::now() - since > std::chrono::milliseconds(LONG_MS / 2);
}

/* A UI thread that drains the queue every millisecond until stopped. */
class ui_thread {
public:
    ui_thread() : thread_([this] {
        while (!stop_) {
            ui_job_drain();
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
    }) {}
    ~ui_thread()
    {
        stop_ = true;
        thread_.join();
        ui_job_drain();
    }

private:
    std::atomic<bool> stop_{false};
    std::thread thread_;
};

}  // namespace

TEST(run_returns_once_the_ui_thread_ran_it)
{
    ui_thread ui;
    int value = 0;
    EXPECT_TRUE(ui_job_run([] {}, 1000));
    EXPECT_TRUE(ui_job_call([&] { value = 42; }, 1000));
    EXPECT_EQ(value, 42);
}

TEST(a_call_that_times_out_is_taken_back_and_never_runs)
{
    ui_job_drain();                                   /* nothing left from earlier tests */
    auto ran = std::make_shared<std::atomic<bool>>(false);
    EXPECT_FALSE(ui_job_call([ran] { *ran = true; }, 30));   /* no UI thread: nobody takes it */
    ui_job_drain();                                   /* the UI thread gets there late */
    EXPECT_FALSE(ran->load());
}

TEST(a_run_that_times_out_still_runs_later)
{
    ui_job_drain();
    auto ran = std::make_shared<std::atomic<bool>>(false);
    EXPECT_FALSE(ui_job_run([ran] { *ran = true; }, 30));
    EXPECT_FALSE(ran->load());
    ui_job_drain();
    EXPECT_TRUE(ran->load());
}

TEST(a_call_already_started_is_waited_for_past_its_timeout)
{
    ui_thread ui;
    int value = 0;
    const auto start = std::chrono::steady_clock::now();
    /* The job outlives the 20 ms timeout; the UI thread started it, so the call must wait, or the
     * job would write to `value` after this frame returned. */
    EXPECT_TRUE(ui_job_call([&] {
        std::this_thread::sleep_for(std::chrono::milliseconds(120));
        value = 7;
    }, 20));
    EXPECT_EQ(value, 7);
    EXPECT_TRUE(std::chrono::steady_clock::now() - start >= std::chrono::milliseconds(100));
}

/* The UI thread is this test, and it does not take jobs while it waits for the other thread. */
TEST(waiters_are_let_go_when_the_ui_thread_has_to_wait_itself)
{
    ui_job_drain();
    auto called = std::make_shared<std::atomic<bool>>(false), ran = std::make_shared<std::atomic<bool>>(false);
    std::atomic<int> waiting{0};
    std::thread calls([&] { waiting++; EXPECT_FALSE(ui_job_call([called] { *called = true; }, LONG_MS)); });
    std::thread runs([&] { waiting++; EXPECT_FALSE(ui_job_run([ran] { *ran = true; }, LONG_MS)); });
    while (waiting < 2) std::this_thread::yield();
    std::this_thread::sleep_for(UNTIL_THEY_SLEEP);
    const auto start = std::chrono::steady_clock::now();
    {
        const UiJobWaitersLetGo wait;
        calls.join();
        runs.join();
    }
    EXPECT_FALSE(took_long(start));
    ui_job_drain();
    EXPECT_FALSE(called->load());
    EXPECT_TRUE(ran->load());
}

TEST(nobody_waits_for_the_ui_thread_until_its_own_wait_is_over)
{
    ui_job_drain();
    auto ran = std::make_shared<std::atomic<int>>(0);
    const auto start = std::chrono::steady_clock::now();
    {
        const UiJobWaitersLetGo outer;
        { const UiJobWaitersLetGo inner; }
        std::thread([ran] {
            EXPECT_FALSE(ui_job_call([ran] { *ran += 1; }, LONG_MS));
            EXPECT_FALSE(ui_job_run([ran] { *ran += 10; }, LONG_MS));
        }).join();
    }
    EXPECT_FALSE(took_long(start));
    ui_thread ui;
    EXPECT_TRUE(ui_job_call([ran] { *ran += 100; }, LONG_MS));
    EXPECT_EQ(ran->load(), 110);
}

/* It writes to the frame of its caller, who therefore cannot be let go. */
TEST(caller_of_the_job_that_waits_is_not_let_go)
{
    ui_thread ui;
    int value = 0;
    EXPECT_TRUE(ui_job_call([&] {
        const UiJobWaitersLetGo wait;
        std::this_thread::sleep_for(UNTIL_THEY_SLEEP);
        value = 7;
    }, LONG_MS));
    EXPECT_EQ(value, 7);
}

TEST(jobs_run_oldest_first_and_only_once)
{
    ui_job_drain();
    auto order = std::make_shared<std::string>();
    std::thread a([order] { ui_job_run([order] { *order += "a"; }, 2000); });
    std::this_thread::sleep_for(std::chrono::milliseconds(20));
    std::thread b([order] { ui_job_run([order] { *order += "b"; }, 2000); });
    std::this_thread::sleep_for(std::chrono::milliseconds(20));
    ui_job_drain();
    a.join();
    b.join();
    ui_job_drain();
    EXPECT_STREQ(order->c_str(), "ab");
}

TEST(many_threads_calling_at_once_each_get_their_own_result)
{
    ui_thread ui;
    std::atomic<int> wrong{0};
    std::thread callers[6];
    for (int t = 0; t < 6; t++) {
        callers[t] = std::thread([t, &wrong] {
            for (int i = 0; i < 200; i++) {
                int mine = -1;
                if (!ui_job_call([&] { mine = t * 1000 + i; }, 2000) || mine != t * 1000 + i) wrong++;
            }
        });
    }
    for (auto &c : callers) c.join();
    EXPECT_EQ(wrong.load(), 0);
}

#endif /* LIFECYCLE_HOST_TEST */
