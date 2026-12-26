/**
 * @file  deaf_work.h
 * @brief Work that does not hear the stop sign until the test lets it go on.
 */
#pragma once

#include "scripted_work.h"
#include "tools/host_test.h"
#include "tools/host_test_gate.h"

#include <atomic>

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

/* Until a task of this name can start again: then nothing uses the test's own objects any more, and the next test finds
 * nothing left behind. */
inline void wait_until_gone(const char *name)
{
    BackgroundTask task(name, 4096, BackgroundTask::LONGEST_STOP);
    while (task.start(work_until_stopped()) == TaskStart::LeftBehind) std::this_thread::yield();
    EXPECT_TRUE(task.stop());
}
