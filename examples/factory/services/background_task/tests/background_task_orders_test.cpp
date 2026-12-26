#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  background_task_orders_test.cpp
 * @brief Host tests for orders of starting, stopping and destroying a BackgroundTask that few would think of.
 */
#include "tools/host_test.h"

#include "core/memory/tests/allocation_control.h"
#include "deaf_work.h"

#include <atomic>
#include <memory>
#include <thread>

namespace {

using std::chrono::milliseconds;

constexpr size_t STACK = 4096;
constexpr milliseconds PLENTY(4000);

/* It takes a moment to go, as one that closes a file does. */
class SlowToGo final : public TaskWork {
public:
    explicit SlowToGo(std::atomic<bool> &is_gone) : is_gone_(is_gone) {}
    ~SlowToGo() override
    {
        std::this_thread::sleep_for(milliseconds(30));
        is_gone_ = true;
    }
    bool run(StopSign &stop) override { return stop.wait_for(std::chrono::hours(24)); }

private:
    std::atomic<bool> &is_gone_;
};

}   // namespace

TEST(background_task_destroyed_by_its_own_work_counts_as_left_behind)
{
    struct Gates { Gate has_started, is_destroyed, may_end; };
    const auto gates = std::make_shared<Gates>();       /* the work has it too: nothing here waits for its end */
    auto task = std::make_unique<BackgroundTask>("own", STACK, PLENTY);
    BackgroundTask *const started = task.get();
    started->start(work_that([&task, gates](StopSign &stop) {
        gates->has_started.wait();                      /* start() uses the object until it returns */
        task.reset();
        EXPECT_TRUE(stop.is_set());
        gates->is_destroyed.open();
        gates->may_end.wait();
        return true;
    }));
    gates->has_started.open();
    gates->is_destroyed.wait();
    {
        BackgroundTask again("own", STACK, PLENTY);
        EXPECT_TRUE(again.start(work_until_stopped()) == TaskStart::LeftBehind);
    }
    gates->may_end.open();
    wait_until_gone("own");
}

TEST(background_task_has_destroyed_its_work_when_it_has_stopped)
{
    std::atomic<bool> is_gone{ false };
    BackgroundTask task("slow", STACK, PLENTY);
    task.start(std::make_shared<SlowToGo>(is_gone));
    EXPECT_TRUE(task.stop());
    EXPECT_TRUE(is_gone);
}

TEST(background_task_whose_work_throws_anything_has_failed)
{
    BackgroundTask task("throws", STACK, PLENTY);
    task.start(work_that([](StopSign &) -> bool { throw 7; }));
    wait_until_not_busy(task);
    EXPECT_TRUE(task.state() == TaskState::Failed);
}

TEST(background_task_that_two_threads_give_up_on_is_left_behind_once)
{
    for (int round = 0; round < 3; round++) {
        Gate may_end;
        std::atomic<bool> has_ended{ false };
        {
            BackgroundTask task("both", STACK, milliseconds(250));
            EXPECT_TRUE(task.start(work_that([&](StopSign &) { may_end.wait(); return has_ended = true; })) ==
                        TaskStart::Started);
            std::thread other([&] { task.stop(); });    /* true for the one that finds it given up already */
            task.stop();
            other.join();
            EXPECT_TRUE(task.state() == TaskState::Idle);
            EXPECT_TRUE(task.start(work_until_stopped()) == TaskStart::LeftBehind);
        }
        may_end.open();
        wait_until_gone("both");
        EXPECT_TRUE(has_ended);
    }
}

static size_t most_held_in(int rounds)
{
    const PeakMemory peak;
    BackgroundTask task("again", STACK, PLENTY);
    for (int i = 0; i < rounds; i++) {
        EXPECT_TRUE(task.start(work_until_stopped()) == TaskStart::Started);
        EXPECT_TRUE(task.stop());
    }
    return peak.so_far();
}

TEST(background_task_leaves_no_memory_however_often_it_runs)
{
    most_held_in(5);
    const size_t few = most_held_in(20);
    const size_t many = most_held_in(400);
    EXPECT_TRUE(many < few + 380 * 64);
}

#endif /* LIFECYCLE_HOST_TEST */
