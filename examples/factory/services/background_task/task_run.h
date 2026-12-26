/**
 * @file  task_run.h
 * @brief One start of a BackgroundTask: all that the task and its owner share. It lives until both have let go of it.
 */
#pragma once

#include "background_task.h"

struct BackgroundTask::Run final : StopSign {
    Run(const char *name, std::shared_ptr<TaskWork> work) : name(name), work(std::move(work)) {}

    bool is_set() override;
    bool wait_for(std::chrono::milliseconds time) override;

    void ask_to_stop();
    void finish(TaskState result);
    bool has_ended_within(std::chrono::milliseconds limit);
    TaskState state();

    const char *const name;
    std::shared_ptr<TaskWork> work;         /* used by the task alone */
    std::shared_ptr<Run> self;              /* keeps it for the task until that has begun */
    std::shared_ptr<Run> next;              /* RunsLeftBehind's */

private:
    PreparedMutex mutex_;                   /* guards the fields below */
    PreparedCondition changed_;
    bool is_stopping_ = false;
    TaskState state_ = TaskState::Busy;
};

/* The runs that nobody waits for any more. A task of the same name could still use the same file or part of the watch,
 * and each more would take another stack. */
class RunsLeftBehind {
public:
    typedef BackgroundTask::Run Run;

    void add(std::shared_ptr<Run> run);
    bool is_running(const char *name);
    void forget_ended();                    /* each run calls it when it has ended */

private:
    void remove_ended();

    PreparedMutex mutex_;
    std::shared_ptr<Run> first_;
};

RunsLeftBehind &left_behind();
