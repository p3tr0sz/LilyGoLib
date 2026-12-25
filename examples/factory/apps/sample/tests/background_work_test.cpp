#if defined(LIFECYCLE_HOST_TEST)
#include "apps/sample/application/background_work.h"

#include "tools/host_test.h"

#include <atomic>
#include <new>

namespace {

typedef BackgroundWork::State State;
typedef BackgroundWork::StopSign StopSign;

const std::chrono::milliseconds PLENTY(10000);      /* reached only when a test fails */
const std::chrono::milliseconds NONE(0);
const std::chrono::hours LONGER_THAN_ANYBODY_WAITS(24);

bool until_stopped(StopSign &stop)
{
    return stop.wait_for(LONGER_THAN_ANYBODY_WAITS);
}

void wait_until_not_busy(const BackgroundWork &work)
{
    while (work.state() == State::Busy) std::this_thread::yield();
}

}   // namespace

TEST(sample_work_stop_before_start_does_nothing)
{
    BackgroundWork work(PLENTY);
    EXPECT_TRUE(work.stop());
    EXPECT_TRUE(work.stop());
    EXPECT_TRUE(work.state() == State::Idle);
}

TEST(sample_work_stops_while_busy)
{
    BackgroundWork work(PLENTY);
    EXPECT_TRUE(work.start(until_stopped));
    EXPECT_TRUE(work.state() == State::Busy);
    EXPECT_TRUE(work.stop());
    EXPECT_TRUE(work.state() == State::Idle);
    EXPECT_TRUE(work.stop());
}

TEST(sample_work_that_waits_is_woken_by_stop)
{
    std::atomic<bool> is_waiting(false);
    BackgroundWork work(PLENTY);
    work.start([&](StopSign &stop) {
        is_waiting = true;
        return until_stopped(stop);
    });
    while (!is_waiting) std::this_thread::yield();
    std::this_thread::sleep_for(std::chrono::milliseconds(50));     /* for the last step into the wait */
    EXPECT_TRUE(work.stop());
}

TEST(sample_work_refuses_a_second_start_while_busy)
{
    BackgroundWork work(PLENTY);
    EXPECT_TRUE(work.start(until_stopped));
    EXPECT_FALSE(work.start(until_stopped));
    EXPECT_TRUE(work.stop());
}

TEST(sample_work_reports_success_and_can_start_again)
{
    BackgroundWork work(PLENTY);
    EXPECT_TRUE(work.start([](StopSign &) { return true; }));
    wait_until_not_busy(work);
    EXPECT_TRUE(work.state() == State::Done);
    EXPECT_TRUE(work.start(until_stopped));
    EXPECT_TRUE(work.state() == State::Busy);
}

TEST(sample_work_after_an_error_stops_and_starts_again)
{
    BackgroundWork work(PLENTY);
    EXPECT_TRUE(work.start([](StopSign &) { return false; }));
    wait_until_not_busy(work);
    EXPECT_TRUE(work.state() == State::Failed);
    EXPECT_TRUE(work.start([](StopSign &) -> bool { throw std::bad_alloc(); }));
    wait_until_not_busy(work);
    EXPECT_TRUE(work.state() == State::Failed);
    EXPECT_TRUE(work.stop());
    EXPECT_TRUE(work.state() == State::Idle);
}

TEST(sample_work_that_does_not_stop_in_time_is_left_behind_and_its_result_dropped)
{
    std::atomic<bool> is_released(false);
    std::atomic<bool> has_ended(false);
    {
        BackgroundWork work(NONE);
        EXPECT_TRUE(work.start([&](StopSign &) {
            while (!is_released) std::this_thread::yield();     /* deaf to the stop sign */
            has_ended = true;
            return true;
        }));
        EXPECT_FALSE(work.stop());
        EXPECT_TRUE(work.state() == State::Idle);
    }
    is_released = true;                             /* the owner is gone by now */
    while (!has_ended) std::this_thread::yield();
}

TEST(sample_work_destroyed_while_busy_has_ended_its_thread)
{
    std::atomic<bool> has_ended(false);
    {
        BackgroundWork work(PLENTY);
        work.start([&](StopSign &stop) {
            stop.wait_for(LONGER_THAN_ANYBODY_WAITS);
            has_ended = true;
            return true;
        });
    }
    EXPECT_TRUE(has_ended);
}

TEST(sample_work_started_and_stopped_20_times)
{
    BackgroundWork work(PLENTY);
    for (int i = 0; i < 20; i++) {
        EXPECT_TRUE(work.start(until_stopped));
        EXPECT_TRUE(work.stop());
    }
}
#endif
