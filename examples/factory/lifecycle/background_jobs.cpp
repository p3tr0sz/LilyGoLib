/**
 * @file  background_jobs.cpp
 * @brief Background jobs with a limit on how many worker tasks run them at once (background_jobs.h).
 */
#include "background_jobs.h"

void background_jobs_init(background_jobs_t *jobs, size_t max_workers)
{
    std::lock_guard<std::mutex> lk(jobs->lock);
    jobs->max_workers = max_workers;
    jobs->workers = 0;
    jobs->waiting.clear();
}

bool background_jobs_add(background_jobs_t *jobs, background_job_t job)
{
    std::lock_guard<std::mutex> lk(jobs->lock);
    /* Jobs already waiting go first: a new one does not jump the queue into a free place. */
    if (jobs->workers < jobs->max_workers && jobs->waiting.empty()) {
        jobs->workers++;
        return true;
    }
    jobs->waiting.push_back(job);
    return false;
}

void background_jobs_start_failed(background_jobs_t *jobs, background_job_t job)
{
    std::lock_guard<std::mutex> lk(jobs->lock);
    if (jobs->workers > 0) jobs->workers--;
    jobs->waiting.push_front(job);
}

bool background_jobs_next(background_jobs_t *jobs, background_job_t *out)
{
    std::lock_guard<std::mutex> lk(jobs->lock);
    if (jobs->waiting.empty()) {
        if (jobs->workers > 0) jobs->workers--;
        return false;
    }
    *out = jobs->waiting.front();
    jobs->waiting.pop_front();
    return true;
}

bool background_jobs_retry(background_jobs_t *jobs, background_job_t *out)
{
    std::lock_guard<std::mutex> lk(jobs->lock);
    if (jobs->waiting.empty() || jobs->workers >= jobs->max_workers) return false;
    *out = jobs->waiting.front();
    jobs->waiting.pop_front();
    jobs->workers++;
    return true;
}

size_t background_jobs_workers(background_jobs_t *jobs)
{
    std::lock_guard<std::mutex> lk(jobs->lock);
    return jobs->workers;
}

size_t background_jobs_waiting(background_jobs_t *jobs)
{
    std::lock_guard<std::mutex> lk(jobs->lock);
    return jobs->waiting.size();
}
