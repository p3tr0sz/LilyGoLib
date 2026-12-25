/**
 * @file  background_jobs.h
 * @brief Background jobs with a limit on how many worker tasks run them at once.
 *
 * A worker task costs internal RAM for its stack, so the number of workers is capped. A job that
 * arrives while every worker is busy waits its turn and then runs on a worker that has finished
 * its own job. A job is never dropped and never runs on the caller's stack: when a worker cannot
 * be started the job waits, and the owner tries again later (background_jobs_retry).
 *
 * The caller that adds a job:
 *
 *   if (background_jobs_add(&jobs, job) && !start_worker(job)) background_jobs_start_failed(&jobs, job);
 *
 * The worker task:
 *
 *   do { job.run(job.arg); } while (background_jobs_next(&jobs, &job));
 *   // delete this task
 *
 * Once a second, on the owner's thread:
 *
 *   while (background_jobs_retry(&jobs, &job)) {
 *       if (!start_worker(job)) { background_jobs_start_failed(&jobs, job); break; }
 *   }
 */
#pragma once

#include <deque>
#include <mutex>

#include <stddef.h>

typedef struct {
    void (*run)(void *arg);
    void *arg;
} background_job_t;

typedef struct {
    size_t max_workers;
    size_t workers;                         /* running, or being started */
    std::deque<background_job_t> waiting;   /* oldest first */
    std::mutex lock;
} background_jobs_t;

/* static background_jobs_t jobs; background_jobs_init(&jobs, 2); */
void background_jobs_init(background_jobs_t *jobs, size_t max_workers);

/* Any thread. true: a worker place was taken for this job, start a worker with it now.
 * false: every worker is busy, the job waits for one. */
bool background_jobs_add(background_jobs_t *jobs, background_job_t job);

/* The worker for `job` could not be started: its place is given back and the job goes to the
 * front of the wait. */
void background_jobs_start_failed(background_jobs_t *jobs, background_job_t job);

/* A worker that finished a job. true: `out` is the next job, run it. false: nothing waits, the
 * worker's place is given back and it must exit. */
bool background_jobs_next(background_jobs_t *jobs, background_job_t *out);

/* Jobs wait and a worker place is free (an earlier start failed). true: the place was taken and
 * `out` is the oldest waiting job, start a worker with it. */
bool background_jobs_retry(background_jobs_t *jobs, background_job_t *out);

size_t background_jobs_workers(background_jobs_t *jobs);
size_t background_jobs_waiting(background_jobs_t *jobs);
