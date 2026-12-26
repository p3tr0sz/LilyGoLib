/**
 * @file  worker_state.h
 * @brief An on-demand worker task: its first request starts it, it exits after it has had nothing
 *        to do for a while, and no request is ever left queued with no worker to take it.
 *
 * The platform half supplies the lock, the message queue and the task calls (worker_platform_t).
 * Every function here makes its decision with that lock held, so a request and the worker's
 * decision to exit can't cross:
 *   - a request queued before the worker looks keeps it running;
 *   - a request made after it has decided finds no worker and starts a new one (the old task takes
 *     no more messages, it is only finishing its exit).
 *
 * The worker task's loop:
 *
 *   for (;;) {
 *       if (worker_has_to_leave(&worker)) break;    // paused: no worker runs until the pause is over
 *       if (wait_for_a_message(idle_timeout)) {     // it stays in the queue
 *           if (!worker_take(&worker, &message)) continue;      // dropped since then
 *           run(&message);
 *           worker_finished(&worker);
 *       } else if (worker_idle_exit(&worker)) {
 *           break;                                  // nothing came: no worker runs from now on
 *       }
 *   }
 *   // delete this task
 *
 * So a message is in the queue, or worker_is_working() says true, until its work is done: whoever empties
 * the queue and then asks knows whether anything is still going on.
 */
#pragma once

#include <stddef.h>

/* The calls marked "lock held" run inside a decision: they must not call back into this block
 * (the lock is not recursive) and must not wait for long. */
typedef struct {
    void (*lock)(void *context);
    void (*unlock)(void *context);
    bool (*start_task)(void *context);                  /* lock held. Create the worker task; false: it couldn't */
    void (*delete_task)(void *context);                 /* lock held. Delete the worker task wherever it is */
    bool (*post)(void *context, const void *message);   /* lock held. Queue one message, no waiting; false: full */
    bool (*take)(void *context, void *message);         /* lock held. The oldest message, no waiting; false: none */
    size_t (*queued)(void *context);                    /* lock held. Messages queued and not taken yet */
    void (*drop_queued)(void *context);                 /* lock held. Empty the queue */
    void *context;
} worker_platform_t;

typedef struct {
    const worker_platform_t *platform;
    bool running;   /* a worker task exists and looks at the queue again before it exits */
    bool paused;    /* requests are refused, and the worker leaves when it is done with its message */
    bool working;   /* it has taken a message and is not done with it */
} worker_state_t;

/* static worker_state_t player = WORKER_STATE_STOPPED(&player_platform); */
#define WORKER_STATE_STOPPED(platform) { (platform), false, false, false }

typedef enum {
    WORKER_POSTED,          /* queued for the worker that runs */
    WORKER_STARTED,         /* a worker was started for it, and it is queued */
    WORKER_START_FAILED,    /* no worker could start: dropped, and the next request tries again */
    WORKER_QUEUE_FULL,      /* the queue is full: dropped */
    WORKER_PAUSED,          /* dropped */
} worker_request_result_t;

/* Any thread: starts a worker if none runs, then queues the message. */
worker_request_result_t worker_request(worker_state_t *worker, const void *message);

/* The worker: takes the oldest message and works from here on. false: there is none any more. */
bool worker_take(worker_state_t *worker, void *message);

/* The worker, when it is done with the message it took. */
void worker_finished(worker_state_t *worker);

/* The worker, when its wait for a message timed out. true: exit now; from here on no worker runs,
 * so the next request starts a new one. false: a message came while it decided; take it. */
bool worker_idle_exit(worker_state_t *worker);

/* Refuses every request until worker_resume(), drops the queued ones and asks a running worker to leave. `wake_up`
 * is a message without work, for a worker that waits for one. Wait until worker_running() says false; if that takes
 * too long, resume: the worker goes on as if nothing had happened. */
void worker_pause(worker_state_t *worker, const void *wake_up);
void worker_resume(worker_state_t *worker);

/* The worker, before it waits for a message. true: exit now, as after worker_idle_exit(). */
bool worker_has_to_leave(worker_state_t *worker);

/* Deletes the worker task wherever it is and drops every queued message (before deep sleep); the
 * next request starts a new worker. A worker that has already decided to exit is left to finish.
 * true: a worker was running. */
bool worker_stop(worker_state_t *worker);

/* A worker runs, busy or waiting for a message. */
bool worker_running(const worker_state_t *worker);

/* The worker has taken a message and is not done with it. */
bool worker_is_working(const worker_state_t *worker);
