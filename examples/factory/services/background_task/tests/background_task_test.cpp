#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  background_task_test.cpp
 * @brief Host tests for starting and stopping a BackgroundTask, from every state it can be in.
 */
#include "tools/host_test.h"

#include "core/lifecycle/refusal_switch.h"
#include "core/memory/tests/allocation_control.h"
#include "scripted_work.h"
#include "tools/host_test_gate.h"

#include <atomic>
#include <new>
#include <thread>

namespace {

using std::chrono::milliseconds;

constexpr size_t STACK = 4096;
constexpr milliseconds PLENTY(4000);                /* reached only when a test fails */

struct Bench {
    BackgroundTask task{ "test", STACK, PLENTY };
};

}   // namespace

TEST(background_task_that_never_started_stops_at_once_as_often_as_asked)
{
    Bench bench;
    bench.task.ask_to_stop();
    EXPECT_TRUE(bench.task.stop());
    EXPECT_TRUE(bench.task.stop());
    EXPECT_TRUE(bench.task.state() == TaskState::Idle);
}

TEST(background_task_stops_while_busy_and_then_stopping_again_does_nothing)
{
    Bench bench;
    EXPECT_TRUE(bench.task.start(work_until_stopped()) == TaskStart::Started);
    EXPECT_TRUE(bench.task.state() == TaskState::Busy);
    EXPECT_TRUE(bench.task.stop());
    EXPECT_TRUE(bench.task.state() == TaskState::Idle);
    EXPECT_TRUE(bench.task.stop());
}

TEST(background_task_that_waits_is_woken_by_the_stop)
{
    Bench bench;
    Gate is_waiting;
    bench.task.start(work_that([&](StopSign &stop) {
        EXPECT_FALSE(stop.is_set());
        EXPECT_FALSE(stop.wait_for(milliseconds(1)));       /* nobody has asked yet */
        is_waiting.open();
        return stop.wait_for(std::chrono::hours(24)) && stop.is_set();
    }));
    is_waiting.wait();
    std::this_thread::sleep_for(milliseconds(20));          /* for the last step into the wait */
    EXPECT_TRUE(bench.task.stop());
}

TEST(background_task_without_memory_for_its_work_does_not_start)
{
    struct Large {
        explicit Large(int) { throw std::bad_alloc(); }
    };
    EXPECT_TRUE(make_work<Large>(1) == nullptr);
    EXPECT_EQ(*make_work<int>(7), 7);
    BackgroundTask task("test", STACK, PLENTY);
    EXPECT_TRUE(task.start(nullptr) == TaskStart::NoMemory);
    EXPECT_TRUE(task.state() == TaskState::Idle);
    task.start(work_until_stopped());
    EXPECT_TRUE(task.start(nullptr) == TaskStart::Busy);
}

TEST(background_task_refuses_a_second_start_while_busy)
{
    Bench bench;
    std::atomic<bool> has_second_run{ false };
    EXPECT_TRUE(bench.task.start(work_until_stopped()) == TaskStart::Started);
    EXPECT_TRUE(bench.task.start(work_that([&](StopSign &) { return has_second_run = true; })) == TaskStart::Busy);
    EXPECT_TRUE(bench.task.stop());
    EXPECT_FALSE(has_second_run);
}

TEST(background_task_says_how_the_work_ended_and_starts_again)
{
    Bench bench;
    int answer = 0;                                         /* no atomic: the state says when it may be read */
    bench.task.start(work_that([&](StopSign &) { answer = 42; return true; }));
    wait_until_not_busy(bench.task);
    EXPECT_TRUE(bench.task.state() == TaskState::Done);
    EXPECT_EQ(answer, 42);
    bench.task.start(work_that([](StopSign &) { return false; }));
    wait_until_not_busy(bench.task);
    EXPECT_TRUE(bench.task.state() == TaskState::Failed);
    bench.task.start(work_that([](StopSign &) -> bool { throw std::bad_alloc(); }));
    wait_until_not_busy(bench.task);
    EXPECT_TRUE(bench.task.state() == TaskState::Failed);
    EXPECT_TRUE(bench.task.stop());
    EXPECT_TRUE(bench.task.state() == TaskState::Idle);
}

TEST(background_task_asked_to_stop_does_not_hold_up_who_asked_and_keeps_its_result)
{
    Bench bench;
    Gate may_end;
    bench.task.start(work_that([&](StopSign &stop) {
        stop.wait_for(std::chrono::hours(24));
        may_end.wait();                                     /* it finishes a file, for example */
        return true;
    }));
    bench.task.ask_to_stop();
    EXPECT_TRUE(bench.task.state() == TaskState::Busy);
    may_end.open();
    wait_until_not_busy(bench.task);
    EXPECT_TRUE(bench.task.state() == TaskState::Done);
}

TEST(background_task_has_let_go_of_its_work_when_it_has_stopped)
{
    Bench bench;
    const std::shared_ptr<TaskWork> work = work_until_stopped();
    bench.task.start(work);
    EXPECT_TRUE(bench.task.stop());
    EXPECT_EQ(work.use_count(), 1);
}

TEST(background_task_that_goes_while_busy_has_ended_its_work)
{
    std::atomic<bool> has_ended{ false };
    {
        Bench bench;
        bench.task.start(work_that([&](StopSign &stop) {
            stop.wait_for(std::chrono::hours(24));
            return has_ended = true;
        }));
    }
    EXPECT_TRUE(has_ended);
}

TEST(background_task_stopped_by_its_own_work_ends_when_that_returns)
{
    Bench bench;
    std::atomic<bool> has_stopped{ true }, is_asked{ false };
    bench.task.start(work_that([&](StopSign &stop) {
        has_stopped = bench.task.stop();
        is_asked = stop.is_set();
        return true;
    }));
    wait_until_not_busy(bench.task);
    EXPECT_FALSE(has_stopped);
    EXPECT_TRUE(is_asked);
    EXPECT_TRUE(bench.task.state() == TaskState::Done);
    EXPECT_TRUE(bench.task.stop());
}

TEST(background_task_that_ends_by_itself_just_as_it_is_stopped_has_stopped)
{
    for (int round = 0; round < 300; round++) {
        Bench bench;
        bench.task.start(work_that([](StopSign &) { return true; }));
        for (int i = 0; i < round % 20; i++) std::this_thread::yield();
        EXPECT_TRUE(bench.task.stop());
        EXPECT_TRUE(bench.task.state() == TaskState::Idle);
    }
}

TEST(background_task_stopped_by_two_threads_at_once_has_stopped_for_both)
{
    for (int round = 0; round < 50; round++) {
        Bench bench;
        bench.task.start(work_until_stopped());
        std::thread other([&] { EXPECT_TRUE(bench.task.stop()); });
        EXPECT_TRUE(bench.task.stop());
        other.join();
        EXPECT_TRUE(bench.task.state() == TaskState::Idle);
    }
}

TEST(background_task_started_and_stopped_20_times)
{
    Bench bench;
    for (int round = 0; round < 20; round++) {
        EXPECT_TRUE(bench.task.start(work_until_stopped()) == TaskStart::Started);
        EXPECT_TRUE(bench.task.stop());
    }
}

TEST(background_task_without_memory_for_its_stack_says_so_and_works_later)
{
    Bench bench;
    std::weak_ptr<TaskWork> refused;
    {
        const std::shared_ptr<TaskWork> work = work_until_stopped();
        refused = work;
        refusal_switch_arm("test");
        EXPECT_TRUE(bench.task.start(work) == TaskStart::NoMemory);
    }
    EXPECT_TRUE(refused.expired());
    EXPECT_TRUE(bench.task.state() == TaskState::Idle);
    EXPECT_TRUE(bench.task.stop());
    EXPECT_TRUE(bench.task.start(work_until_stopped()) == TaskStart::Started);
    EXPECT_TRUE(bench.task.stop());
}

TEST(background_task_without_any_memory_says_so)
{
    Bench bench;
    const std::shared_ptr<TaskWork> work = work_until_stopped();
    TaskStart result;
    {
        const NoMemory nothing_left;
        result = bench.task.start(work);
    }
    EXPECT_TRUE(result == TaskStart::NoMemory);
    EXPECT_TRUE(bench.task.state() == TaskState::Idle);
    EXPECT_EQ(work.use_count(), 1);
}

TEST(background_task_cuts_a_stop_limit_that_would_hold_up_closing_an_app)
{
    EXPECT_TRUE(BackgroundTask("test", STACK, milliseconds(500)).stop_limit() == milliseconds(500));
    EXPECT_TRUE(BackgroundTask("test", STACK, std::chrono::hours(1)).stop_limit() == BackgroundTask::LONGEST_STOP);
    EXPECT_TRUE(BackgroundTask::LONGEST_STOP < std::chrono::seconds(5));
}

#endif /* LIFECYCLE_HOST_TEST */
