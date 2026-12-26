#include "task_run.h"

#include "core/time/steady_wait.h"

#include <cstring>

bool BackgroundTask::Run::is_set()
{
    std::lock_guard<std::mutex> lock(mutex_);
    return is_stopping_;
}

bool BackgroundTask::Run::wait_for(std::chrono::milliseconds time)
{
    std::unique_lock<std::mutex> lock(mutex_);
    return steady_wait(changed_, lock, time, [this] { return is_stopping_; });
}

void BackgroundTask::Run::ask_to_stop()
{
    std::lock_guard<std::mutex> lock(mutex_);
    is_stopping_ = true;
    changed_.notify_all();
}

void BackgroundTask::Run::finish(TaskState result)
{
    std::lock_guard<std::mutex> lock(mutex_);
    state_ = result;
    changed_.notify_all();
}

bool BackgroundTask::Run::has_ended_within(std::chrono::milliseconds limit)
{
    std::unique_lock<std::mutex> lock(mutex_);
    return steady_wait(changed_, lock, limit, [this] { return state_ != TaskState::Busy; });
}

TaskState BackgroundTask::Run::state()
{
    std::lock_guard<std::mutex> lock(mutex_);
    return state_;
}

/* `run` may have ended while it was on its way here. */
void RunsLeftBehind::add(std::shared_ptr<Run> run)
{
    std::lock_guard<std::mutex> lock(mutex_);
    run->next = std::move(first_);
    first_ = std::move(run);
    remove_ended();
}

bool RunsLeftBehind::is_running(const char *name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    remove_ended();
    for (const Run *run = first_.get(); run; run = run->next.get()) {
        if (!strcmp(run->name, name)) return true;
    }
    return false;
}

void RunsLeftBehind::forget_ended()
{
    std::lock_guard<std::mutex> lock(mutex_);
    remove_ended();
}

void RunsLeftBehind::remove_ended()
{
    for (std::shared_ptr<Run> *link = &first_; *link;) {
        Run &run = **link;
        if (run.state() == TaskState::Busy) link = &run.next;
        else *link = std::shared_ptr<Run>(std::move(run.next));
    }
}

/* Never destroyed: on the computer a task may still end while the program does. */
RunsLeftBehind &left_behind()
{
    static RunsLeftBehind &runs = *new RunsLeftBehind;
    return runs;
}
