#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  task_run_test.cpp
 * @brief Host tests for work that does not end in time, and for work that needs the board lock to end.
 */
#include "tools/host_test.h"

#include "core/lifecycle/tests/fake_platform.h"
#include "scripted_work.h"
#include "tools/host_test_gate.h"
#include "services/board/board_lock.h"

#include <atomic>
#include <string>
#include <thread>

namespace {

using std::chrono::milliseconds;

constexpr size_t STACK = 4096;
constexpr milliseconds PLENTY(4000);

/* Deaf to the stop sign until the test lets it go on. */
struct DeafWork {
    std::shared_ptr<TaskWork> work()
    {
        return work_that([this](StopSign &) {
            may_go_on.wait();
            has_ended = true;
            return true;
        });
    }
    Gate may_go_on;
    std::atomic<bool> has_ended{ false };
};

/* Until a task of this name can start again, so that the next test finds nothing left behind. */
void wait_until_gone(const char *name)
{
    BackgroundTask task(name, STACK, PLENTY);
    while (task.start(work_until_stopped()) == TaskStart::LeftBehind) std::this_thread::yield();
    EXPECT_TRUE(task.stop());
}

int times_held()
{
    int times = 0;
    while (board_lock.give()) times++;
    return times;
}

}   // namespace

TEST(background_task_that_does_not_end_in_time_is_left_behind_and_its_result_dropped)
{
    DeafWork deaf;
    test_platform_clear_log();
    BackgroundTask task("deaf", STACK, milliseconds(0));
    task.start(deaf.work());
    EXPECT_FALSE(task.stop());
    EXPECT_TRUE(task.state() == TaskState::Idle);
    EXPECT_EQ(std::string(test_platform_log()), "task 'deaf' did not end within 0 ms and is left behind\n");
    EXPECT_TRUE(task.stop());                               /* there is nothing to stop any more */
    deaf.may_go_on.open();
    while (!deaf.has_ended) std::this_thread::yield();
    EXPECT_TRUE(task.state() == TaskState::Idle);
    wait_until_gone("deaf");
}

TEST(background_task_left_behind_keeps_its_work_alive_after_the_app_is_gone)
{
    DeafWork deaf;
    std::weak_ptr<TaskWork> work;
    {
        BackgroundTask task("deaf", STACK, milliseconds(10));
        const std::shared_ptr<TaskWork> of_the_app = deaf.work();
        work = of_the_app;
        task.start(of_the_app);
    }                                                       /* the app is destroyed */
    EXPECT_FALSE(work.expired());
    deaf.may_go_on.open();
    wait_until_gone("deaf");
    EXPECT_TRUE(work.expired());
}

TEST(background_task_does_not_start_beside_one_of_its_name_that_was_left_behind)
{
    DeafWork first, other;
    {
        BackgroundTask task("deaf", STACK, milliseconds(0)), another("other", STACK, milliseconds(0));
        task.start(first.work());
        another.start(other.work());
    }
    BackgroundTask again("deaf", STACK, PLENTY), unrelated("unrelated", STACK, PLENTY);
    EXPECT_TRUE(again.start(work_until_stopped()) == TaskStart::LeftBehind);
    EXPECT_TRUE(again.state() == TaskState::Idle);
    EXPECT_TRUE(unrelated.start(work_until_stopped()) == TaskStart::Started);
    first.may_go_on.open();
    wait_until_gone("deaf");
    EXPECT_TRUE(again.start(work_until_stopped()) == TaskStart::Started);
    BackgroundTask second("other", STACK, PLENTY);
    EXPECT_TRUE(second.start(work_until_stopped()) == TaskStart::LeftBehind);
    other.may_go_on.open();
    wait_until_gone("other");
}

TEST(background_task_that_needs_the_board_lock_to_end_gets_it_from_the_thread_that_stops_it)
{
    BackgroundTask task("card", STACK, PLENTY);
    board_lock_take();
    board_lock_take();                                      /* the round of the loop, and an event of LVGL in it */
    Gate has_begun;
    std::atomic<bool> has_written{ false };
    task.start(work_that([&](StopSign &) {
        has_begun.open();
        board_lock_take();
        has_written = true;
        board_lock_give();
        return true;
    }));
    has_begun.wait();
    EXPECT_FALSE(has_written);
    EXPECT_TRUE(task.stop());
    EXPECT_TRUE(has_written);
    EXPECT_EQ(times_held(), 2);
}

TEST(background_task_that_has_ended_already_is_stopped_without_giving_the_board_lock_back)
{
    BackgroundTask task("card", STACK, PLENTY);
    task.start(work_that([](StopSign &) { return true; }));
    wait_until_not_busy(task);
    board_lock_take();
    std::atomic<bool> has_lock{ false };
    std::thread waiting([&] {
        board_lock_take();
        has_lock = true;
        board_lock_give();
    });
    std::this_thread::sleep_for(milliseconds(20));
    EXPECT_TRUE(task.stop());
    EXPECT_FALSE(has_lock);
    EXPECT_EQ(times_held(), 1);
    waiting.join();
}

#endif /* LIFECYCLE_HOST_TEST */
