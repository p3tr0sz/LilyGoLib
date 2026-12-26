/**
 * @file  worker_state.cpp
 * @brief When an on-demand worker starts and exits, decided under its lock (worker_state.h).
 */
#include "worker_state.h"

namespace {

/* The worker's lock, held for one decision. */
class held_lock {
public:
    explicit held_lock(const worker_platform_t *platform) : platform_(platform)
    {
        platform_->lock(platform_->context);
    }

    ~held_lock()
    {
        platform_->unlock(platform_->context);
    }

    held_lock(const held_lock &) = delete;
    held_lock &operator=(const held_lock &) = delete;

private:
    const worker_platform_t *platform_;
};

}  // namespace

worker_request_result_t worker_request(worker_state_t *worker, const void *message)
{
    const worker_platform_t *platform = worker->platform;
    held_lock lock(platform);

    if (worker->paused) return WORKER_PAUSED;
    worker_request_result_t result = WORKER_POSTED;
    if (!worker->running) {
        if (!platform->start_task(platform->context)) return WORKER_START_FAILED;
        worker->running = true;
        result = WORKER_STARTED;
    }
    if (!platform->post(platform->context, message)) return WORKER_QUEUE_FULL;
    return result;
}

bool worker_take(worker_state_t *worker, void *message)
{
    const worker_platform_t *platform = worker->platform;
    held_lock lock(platform);
    if (!platform->take(platform->context, message)) return false;
    worker->working = true;
    return true;
}

void worker_finished(worker_state_t *worker)
{
    held_lock lock(worker->platform);
    worker->working = false;
}

bool worker_idle_exit(worker_state_t *worker)
{
    const worker_platform_t *platform = worker->platform;
    held_lock lock(platform);

    if (platform->queued(platform->context) > 0) return false;   /* it came while we decided */
    worker->running = false;
    return true;
}

void worker_pause(worker_state_t *worker, const void *wake_up)
{
    const worker_platform_t *platform = worker->platform;
    held_lock lock(platform);
    worker->paused = true;
    platform->drop_queued(platform->context);
    if (worker->running) platform->post(platform->context, wake_up);
}

void worker_resume(worker_state_t *worker)
{
    held_lock lock(worker->platform);
    worker->paused = false;
}

bool worker_has_to_leave(worker_state_t *worker)
{
    const worker_platform_t *platform = worker->platform;
    held_lock lock(platform);
    if (!worker->paused) return false;
    platform->drop_queued(platform->context);
    worker->running = false;
    return true;
}

bool worker_stop(worker_state_t *worker)
{
    const worker_platform_t *platform = worker->platform;
    held_lock lock(platform);

    const bool was_running = worker->running;
    if (was_running) {
        platform->delete_task(platform->context);
        worker->running = false;
        worker->working = false;
    }
    platform->drop_queued(platform->context);
    return was_running;
}

bool worker_running(const worker_state_t *worker)
{
    held_lock lock(worker->platform);
    return worker->running;
}

bool worker_is_working(const worker_state_t *worker)
{
    held_lock lock(worker->platform);
    return worker->working;
}
