/**
 * @file  ui_job_queue.cpp
 * @brief Jobs other threads hand to the UI thread (ui_job_queue.h).
 */
#include "ui_job_queue.h"

#include "core/time/steady_wait.h"

#include <algorithm>
#include <chrono>
#include <condition_variable>
#include <deque>
#include <memory>
#include <mutex>

namespace {

struct ui_job {
    std::function<void()> fn;
    bool started = false;      /* the UI thread took it: it will finish */
    bool done = false;
};

std::mutex s_mutex;
std::condition_variable s_done;                     /* a job is done, or the waiters are let go */
std::deque<std::shared_ptr<ui_job>> s_jobs;
int s_letting_go = 0;                               /* UiJobWaitersLetGo that exist now */

/* Queues the job with the lock held by `lock`, then waits for it up to the timeout. */
bool queue_and_wait(const std::shared_ptr<ui_job> &job, std::unique_lock<std::mutex> &lock,
                    uint32_t timeout_ms)
{
    s_jobs.push_back(job);
    steady_wait(s_done, lock, std::chrono::milliseconds(timeout_ms), [&] { return job->done || s_letting_go > 0; });
    return job->done;
}

std::shared_ptr<ui_job> make_job(std::function<void()> fn)
{
    auto job = std::make_shared<ui_job>();
    job->fn = std::move(fn);
    return job;
}

}  // namespace

bool ui_job_run(std::function<void()> fn, uint32_t timeout_ms)
{
    auto job = make_job(std::move(fn));
    std::unique_lock<std::mutex> lock(s_mutex);
    return queue_and_wait(job, lock, timeout_ms);
}

bool ui_job_call(std::function<void()> fn, uint32_t timeout_ms)
{
    auto job = make_job(std::move(fn));
    std::unique_lock<std::mutex> lock(s_mutex);
    if (queue_and_wait(job, lock, timeout_ms)) return true;
    if (!job->started) {
        s_jobs.erase(std::find(s_jobs.begin(), s_jobs.end(), job));   /* never runs now */
        return false;
    }
    s_done.wait(lock, [&] { return job->done; });                     /* it uses our frame */
    return true;
}

void ui_job_drain(void)
{
    for (;;) {
        std::shared_ptr<ui_job> job;
        {
            std::lock_guard<std::mutex> lock(s_mutex);
            if (s_jobs.empty()) return;
            job = s_jobs.front();
            s_jobs.pop_front();
            job->started = true;
        }
        job->fn();
        {
            std::lock_guard<std::mutex> lock(s_mutex);
            job->done = true;
        }
        s_done.notify_all();
    }
}

UiJobWaitersLetGo::UiJobWaitersLetGo()
{
    {
        std::lock_guard<std::mutex> lock(s_mutex);
        s_letting_go++;
    }
    s_done.notify_all();
}

UiJobWaitersLetGo::~UiJobWaitersLetGo()
{
    std::lock_guard<std::mutex> lock(s_mutex);
    s_letting_go--;
}
