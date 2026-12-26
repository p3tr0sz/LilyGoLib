#include "background_task.h"

#include "core/lifecycle/lifecycle_log.h"
#include "core/lifecycle/lock_break.h"
#include "services/board/board_lock.h"
#include "start_task.h"
#include "task_run.h"

#include <algorithm>
#include <cstdio>

/* What this task is carrying out: BackgroundTask::Run. */
static thread_local const void *t_run = nullptr;

BackgroundTask::BackgroundTask(const char *name, size_t stack_bytes, std::chrono::milliseconds stop_limit)
    : name_(name), stack_bytes_(stack_bytes), stop_limit_(std::min(stop_limit, LONGEST_STOP))
{
}

/* The work is still there when it destroys its own task: that is left behind too. */
BackgroundTask::~BackgroundTask()
{
    stop();
    if (const std::shared_ptr<Run> run = current()) left_behind().add(run);
}

/* On the task. The work goes first, so that nothing of it is left when the owner hears that it has ended. */
void BackgroundTask::carry_out(void *run_of_the_task)
{
    const std::shared_ptr<Run> run = std::move(static_cast<Run *>(run_of_the_task)->self);
    t_run = run.get();
    TaskState result = TaskState::Failed;
    try {
        if (run->work->run(*run)) result = TaskState::Done;
    } catch (...) {
        /* It must not leave the task; it is a failure like any other. */
    }
    run->work.reset();
    run->finish(result);
    left_behind().forget_ended();
}

TaskStart BackgroundTask::start(std::shared_ptr<TaskWork> work)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (run_ && run_->state() == TaskState::Busy) return TaskStart::Busy;
    if (!work) return TaskStart::NoMemory;
    std::shared_ptr<Run> run;
    try {
        if (left_behind().is_running(name_)) return TaskStart::LeftBehind;
        run = std::make_shared<Run>(name_, std::move(work));
    } catch (const std::bad_alloc &) {
        return TaskStart::NoMemory;
    }
    run->self = run;
    if (!start_task(name_, stack_bytes_, carry_out, run.get())) {
        run->self.reset();
        return TaskStart::NoMemory;
    }
    run_ = std::move(run);
    return TaskStart::Started;
}

std::shared_ptr<BackgroundTask::Run> BackgroundTask::current() const
{
    std::lock_guard<std::mutex> lock(mutex_);
    return run_;
}

/* false: another task has stopped it at the same time. */
bool BackgroundTask::forget(const std::shared_ptr<Run> &run)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (run_ != run) return false;
    run_.reset();
    return true;
}

void BackgroundTask::ask_to_stop()
{
    if (const std::shared_ptr<Run> run = current()) run->ask_to_stop();
}

bool BackgroundTask::stop()
{
    const std::shared_ptr<Run> run = current();
    if (!run) return true;
    run->ask_to_stop();
    if (t_run == run.get()) return false;
    const std::chrono::milliseconds limit = SharedStopLimit::for_this_thread(stop_limit_);
    bool has_ended = run->state() != TaskState::Busy;
    if (!has_ended) {
        const LockBreakIfHeld unlocked(board_lock);
        has_ended = run->has_ended_within(limit);
    }
    if (!forget(run) || has_ended) return has_ended;
    left_behind().add(run);
    char line[96];
    snprintf(line, sizeof(line), "task '%s' did not end within %d ms and is left behind", name_,
             static_cast<int>(limit.count()));
    lifecycle_log(line);
    return false;
}

TaskState BackgroundTask::state() const
{
    const std::shared_ptr<Run> run = current();
    return run ? run->state() : TaskState::Idle;
}
