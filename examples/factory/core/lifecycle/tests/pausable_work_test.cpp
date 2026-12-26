#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  pausable_work_test.cpp
 * @brief Host tests for PausableWork with real threads: the test itself is the UI thread. Also run under the thread
 *        sanitizer.
 */
#include "tools/host_test.h"
#include "tools/host_test_gate.h"

#include "core/lifecycle/pausable_work.h"

#include <memory>
#include <thread>
#include <vector>

namespace {

using std::chrono::milliseconds;

constexpr milliseconds LONG(20000);          /* never reached: a test that needs it hangs in the block under test */
constexpr milliseconds SHORT(20);
constexpr PausableWork::Patience PATIENT = { LONG, LONG };
constexpr PausableWork::Patience BREAKS_OFF_SOON = { SHORT, LONG };
constexpr PausableWork::Patience IMPATIENT = { milliseconds(0), SHORT };

/* Work that waits for something until it is broken off, like a request for its browser. */
struct Waiting {
    Gate something;
    std::atomic<int> times_broken_off{0};

    static void break_off(void *context)
    {
        auto *self = static_cast<Waiting *>(context);
        self->times_broken_off++;
        self->something.open();
    }
};

/* A worker inside a Run, which ends when the test opens `may_end`: breaking it off does not help. */
struct StubbornWorker {
    explicit StubbornWorker(PausableWork &work) : thread([this, &work] {
        PausableWork::Run run(work, Waiting::break_off, &waiting);
        EXPECT_TRUE(static_cast<bool>(run));
        has_started.open();
        may_end.wait();
        was_broken_off = run.is_broken_off();
    })
    {
        has_started.wait();
    }

    void end()
    {
        may_end.open();
        thread.join();
    }

    Waiting waiting;
    Gate has_started, may_end;
    bool was_broken_off = false;
    std::thread thread;
};

bool can_start(PausableWork &work)
{
    Waiting waiting;
    const PausableWork::Run run(work, Waiting::break_off, &waiting);
    return static_cast<bool>(run);
}

}  // namespace

TEST(work_without_a_run_pauses_at_once_and_starts_again_after_it)
{
    PausableWork work;
    EXPECT_TRUE(work.pause({ milliseconds(0), milliseconds(0) }));
    EXPECT_FALSE(can_start(work));
    work.resume();
    EXPECT_TRUE(can_start(work));
}

TEST(pausing_or_resuming_twice_changes_nothing)
{
    PausableWork work;
    work.resume();
    EXPECT_TRUE(work.pause(IMPATIENT));
    EXPECT_TRUE(work.pause(IMPATIENT));
    EXPECT_FALSE(can_start(work));
    work.resume();
    work.resume();
    EXPECT_TRUE(can_start(work));
}

TEST(work_that_ends_in_time_is_not_broken_off)
{
    PausableWork work;
    StubbornWorker worker(work);
    std::thread ends_it([&] { worker.end(); });
    EXPECT_TRUE(work.pause(PATIENT));
    ends_it.join();
    EXPECT_FALSE(worker.was_broken_off);
    EXPECT_EQ(worker.waiting.times_broken_off, 0);
}

TEST(work_that_waits_for_something_is_broken_off)
{
    PausableWork work;
    Waiting waiting;
    Gate has_started;
    bool was_broken_off = false;
    std::thread worker([&] {
        const PausableWork::Run run(work, Waiting::break_off, &waiting);
        has_started.open();
        waiting.something.wait();
        was_broken_off = run.is_broken_off();
    });
    has_started.wait();
    EXPECT_TRUE(work.pause(BREAKS_OFF_SOON));
    worker.join();
    EXPECT_TRUE(was_broken_off);
    EXPECT_EQ(waiting.times_broken_off, 1);
}

/* Only that nothing comes too early: on a busy computer it may come late. */
TEST(pause_breaks_off_after_the_first_limit_and_gives_up_after_the_second)
{
    using std::chrono::steady_clock;
    constexpr milliseconds LIMIT(100);
    static steady_clock::time_point s_broken_off;
    const auto break_off = [](void *) { s_broken_off = steady_clock::now(); };
    PausableWork work;
    const PausableWork::Run run(work, break_off, nullptr);
    steady_clock::time_point start = steady_clock::now();
    EXPECT_FALSE(work.pause({ LIMIT, milliseconds(0) }));
    EXPECT_TRUE(s_broken_off - start >= LIMIT);

    PausableWork other_work;
    const PausableWork::Run other_run(other_work, break_off, nullptr);
    EXPECT_FALSE(other_work.pause({ milliseconds(0), LIMIT }));
    EXPECT_TRUE(steady_clock::now() - s_broken_off >= LIMIT);
}

TEST(work_that_does_not_end_in_time_is_not_paused_and_may_start_again)
{
    PausableWork work;
    StubbornWorker worker(work);
    EXPECT_FALSE(work.pause(IMPATIENT));
    EXPECT_TRUE(can_start(work));
    worker.end();
    EXPECT_TRUE(worker.was_broken_off);
    EXPECT_TRUE(can_start(work));
}

/* The late end is counted, or the next pause would wait for it for ever, or not at all. */
TEST(next_pause_waits_for_work_that_was_broken_off_before_and_not_again)
{
    PausableWork work;
    StubbornWorker worker(work);
    EXPECT_FALSE(work.pause(IMPATIENT));
    EXPECT_FALSE(work.pause(IMPATIENT));
    EXPECT_EQ(worker.waiting.times_broken_off, 1);
    std::thread ends_it([&] { worker.end(); });
    EXPECT_TRUE(work.pause(PATIENT));
    ends_it.join();
    EXPECT_TRUE(worker.was_broken_off);
    EXPECT_FALSE(can_start(work));
    work.resume();
    EXPECT_TRUE(can_start(work));
}

TEST(work_that_started_after_a_failed_pause_is_not_broken_off)
{
    PausableWork work;
    StubbornWorker old_worker(work);
    EXPECT_FALSE(work.pause(IMPATIENT));
    StubbornWorker new_worker(work);
    old_worker.end();
    new_worker.end();
    EXPECT_TRUE(old_worker.was_broken_off);
    EXPECT_FALSE(new_worker.was_broken_off);
}

TEST(work_that_was_refused_leaves_the_running_one_alone)
{
    PausableWork work;
    StubbornWorker worker(work);
    std::thread pauses([&] { EXPECT_TRUE(work.pause(PATIENT)); });
    while (can_start(work)) std::this_thread::yield();
    EXPECT_FALSE(can_start(work));
    worker.end();
    pauses.join();
    EXPECT_FALSE(worker.was_broken_off);
}

TEST(pause_waits_for_every_run_in_whatever_order_they_end)
{
    const int orders[][3] = { { 0, 1, 2 }, { 2, 1, 0 }, { 1, 0, 2 }, { 1, 2, 0 }, { 0, 2, 1 }, { 2, 0, 1 } };
    for (const auto &order : orders) {
        PausableWork work;
        std::unique_ptr<StubbornWorker> workers[3];
        for (auto &worker : workers) worker = std::make_unique<StubbornWorker>(work);
        for (const int i : order) {
            EXPECT_FALSE(work.pause(IMPATIENT));
            workers[i]->end();
        }
        EXPECT_TRUE(work.pause(IMPATIENT));
        for (const auto &worker : workers) EXPECT_EQ(worker->waiting.times_broken_off, 1);
    }
}

TEST(no_run_is_left_after_a_pause_while_workers_start_and_end_all_the_time)
{
    PausableWork work;
    std::atomic<int> running{0};
    std::atomic<bool> stop{false};
    std::vector<std::thread> workers;
    for (int i = 0; i < 4; i++) {
        workers.emplace_back([&] {
            while (!stop) {
                Waiting waiting;
                const PausableWork::Run run(work, Waiting::break_off, &waiting);
                if (!run) {
                    std::this_thread::yield();
                    continue;
                }
                running++;
                std::this_thread::yield();
                running--;
            }
        });
    }
    for (int round = 0; round < 200; round++) {
        EXPECT_TRUE(work.pause(PATIENT));
        EXPECT_EQ(running, 0);
        work.resume();
        std::this_thread::yield();
    }
    stop = true;
    for (auto &worker : workers) worker.join();
}

#endif /* LIFECYCLE_HOST_TEST */
