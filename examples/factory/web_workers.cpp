/**
 * @file      web_workers.cpp
 * @brief     Background jobs of the web desktop (scans, recordings, downloads) on a capped number
 *            of worker tasks.
 *
 * A worker's stack is internal RAM, which is what Bluetooth and Wi-Fi need too, so at most
 * WEB_WORKERS_MAX run at once. A job past that waits for a worker to finish; a job whose worker
 * could not be started waits for the next try (once a second). It never runs on the caller's
 * stack: the caller is often the HTTP server task, whose stack is half a worker's.
 */
#include "web_internal.h"

#if FACTORY_WEB

#include "core/lifecycle/background_jobs.h"

#define WEB_WORKERS_MAX 2

static background_jobs_t s_jobs{ WEB_WORKERS_MAX, 0, {}, {} };

/* The body of a worker task: its own job, then whatever waits. */
static void worker_main(void *p)
{
    background_job_t *first = (background_job_t *)p;
    background_job_t job = *first;
    delete first;
    do {
        job.run(job.arg);
    } while (background_jobs_next(&s_jobs, &job));
}

static void start_worker(background_job_t job)
{
    background_job_t *first = new background_job_t(job);
    if (web_plat_start_worker(worker_main, first)) return;
    delete first;
    background_jobs_start_failed(&s_jobs, job);
    web_plat_log("[web] no memory for a worker task: the job waits");
}

void web_spawn(void (*fn)(void *), void *arg)
{
    background_job_t job = { fn, arg };
    if (background_jobs_add(&s_jobs, job)) start_worker(job);
}

void web_workers_retry(void)
{
    background_job_t job;
    if (background_jobs_retry(&s_jobs, &job)) start_worker(job);
}

void web_workers_count(web_workers_t *out)
{
    out->running = (int)background_jobs_workers(&s_jobs);
    out->waiting = (int)background_jobs_waiting(&s_jobs);
    out->max = WEB_WORKERS_MAX;
}

#endif /* FACTORY_WEB */
