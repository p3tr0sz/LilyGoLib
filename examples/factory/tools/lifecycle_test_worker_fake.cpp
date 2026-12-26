#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  lifecycle_test_worker_fake.cpp
 * @brief A worker_state platform in one thread (lifecycle_test_worker_fake.h).
 */
#include "lifecycle_test_worker_fake.h"

#include "host_test.h"

static fake_worker *fake_of(void *context)
{
    return (fake_worker *)context;
}

static fake_worker *needing_lock(void *context)
{
    fake_worker *fake = fake_of(context);
    if (!fake->locked) fake->lock_misuses++;
    return fake;
}

static void fake_lock(void *context)
{
    fake_worker *fake = fake_of(context);
    if (fake->locked) fake->lock_misuses++;
    fake->locked = true;
}

static void fake_unlock(void *context)
{
    needing_lock(context)->locked = false;
}

static bool fake_start_task(void *context)
{
    fake_worker *fake = needing_lock(context);
    if (fake->start_refused) return false;
    fake->starts++;
    return true;
}

static void fake_delete_task(void *context)
{
    needing_lock(context)->deletes++;
}

static bool fake_post(void *context, const void *message)
{
    fake_worker *fake = needing_lock(context);
    if (fake->queue.size() >= fake->capacity) return false;
    fake->queue.push_back(*(const int *)message);
    return true;
}

static bool fake_take(void *context, void *message)
{
    fake_worker *fake = needing_lock(context);
    if (fake->queue.empty()) return false;
    *(int *)message = fake->queue.front();
    fake->queue.pop_front();
    return true;
}

static size_t fake_queued(void *context)
{
    return needing_lock(context)->queue.size();
}

static void fake_drop_queued(void *context)
{
    needing_lock(context)->queue.clear();
}

fake_worker::fake_worker()
{
    platform = { fake_lock, fake_unlock, fake_start_task, fake_delete_task,
                 fake_post, fake_take, fake_queued, fake_drop_queued, this };
    worker = WORKER_STATE_STOPPED(&platform);
}

fake_worker::~fake_worker()
{
    EXPECT_EQ(lock_misuses, 0);   /* every decision held the lock, and never took it twice */
    EXPECT_FALSE(locked);         /* and gave it back */
}

bool fake_worker::take(int *message)
{
    return worker_take(&worker, message);
}

#endif /* LIFECYCLE_HOST_TEST */
