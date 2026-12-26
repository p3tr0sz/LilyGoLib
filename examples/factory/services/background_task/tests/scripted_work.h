/**
 * @file  scripted_work.h
 * @brief Work that does what the test says.
 */
#pragma once

#include "services/background_task/background_task.h"

#include <functional>
#include <memory>
#include <thread>

class ScriptedWork final : public TaskWork {
public:
    explicit ScriptedWork(std::function<bool(StopSign &stop)> script) : script_(std::move(script)) {}
    bool run(StopSign &stop) override { return script_(stop); }

private:
    const std::function<bool(StopSign &stop)> script_;
};

inline std::shared_ptr<TaskWork> work_that(std::function<bool(StopSign &stop)> script)
{
    return std::make_shared<ScriptedWork>(std::move(script));
}

inline std::shared_ptr<TaskWork> work_until_stopped()
{
    return work_that([](StopSign &stop) { return stop.wait_for(std::chrono::hours(24)); });
}

inline void wait_until_not_busy(const BackgroundTask &task)
{
    while (task.state() == TaskState::Busy) std::this_thread::yield();
}
