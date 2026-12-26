#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  lifecycle_test_worker_state.cpp
 * @brief Host tests for worker_state, one step at a time: one start for many requests, exit after
 *        idle, no request lost around the exit, a clean stop, a retry after a failed start.
 *
 * Interleavings are written out in order: "a request while the worker decides" is a request made
 * after the worker's wait timed out and before it calls worker_idle_exit (which takes the lock).
 * The fake fails a test whose calls skip the lock (lifecycle_test_worker_fake.h);
 * lifecycle_test_worker_state_threads.cpp runs the same block under real threads.
 */
#include "host_test.h"
#include "lifecycle_test_worker_fake.h"

TEST(first_request_starts_the_worker_and_queues_it)
{
    fake_worker f;
    EXPECT_FALSE(worker_running(&f.worker));
    EXPECT_EQ(f.request(1), WORKER_STARTED);
    EXPECT_EQ(f.starts, 1);
    EXPECT_EQ(f.queue.size(), 1u);
    EXPECT_TRUE(worker_running(&f.worker));
}

TEST(requests_while_it_runs_start_no_second_worker)
{
    fake_worker f;
    int message = 0;
    for (int i = 1; i <= 10; i++) {
        EXPECT_EQ(f.request(i), i == 1 ? WORKER_STARTED : WORKER_POSTED);
        EXPECT_TRUE(f.take(&message));
        EXPECT_EQ(message, i);
    }
    EXPECT_EQ(f.starts, 1);
}

TEST(idle_worker_exits_and_the_next_request_starts_a_new_one)
{
    fake_worker f;
    int message = 0;
    f.request(1);
    f.take(&message);
    EXPECT_TRUE(worker_idle_exit(&f.worker));     /* its wait timed out with nothing queued */
    EXPECT_FALSE(worker_running(&f.worker));
    EXPECT_EQ(f.request(2), WORKER_STARTED);
    EXPECT_EQ(f.starts, 2);
}

TEST(request_while_the_worker_decides_keeps_it_running)
{
    fake_worker f;
    int message = 0;
    f.request(1);
    f.take(&message);
    /* Its wait has timed out; before it takes the lock to decide, a request takes it first. */
    EXPECT_EQ(f.request(2), WORKER_POSTED);
    EXPECT_FALSE(worker_idle_exit(&f.worker));    /* it sees the request and stays */
    EXPECT_TRUE(f.take(&message));
    EXPECT_EQ(message, 2);
    EXPECT_EQ(f.starts, 1);
    EXPECT_TRUE(worker_idle_exit(&f.worker));
}

TEST(request_after_the_worker_decided_starts_another)
{
    fake_worker f;
    int message = 0;
    f.request(1);
    f.take(&message);
    EXPECT_TRUE(worker_idle_exit(&f.worker));     /* decided; its task is only finishing now */
    EXPECT_EQ(f.request(2), WORKER_STARTED);      /* so the request gets a worker of its own */
    EXPECT_EQ(f.starts, 2);
    EXPECT_EQ(f.queue.size(), 1u);
    EXPECT_TRUE(worker_running(&f.worker));
}

TEST(failed_start_drops_the_request_and_the_next_one_tries_again)
{
    fake_worker f;
    f.start_refused = true;
    EXPECT_EQ(f.request(1), WORKER_START_FAILED);
    EXPECT_TRUE(f.queue.empty());                 /* nothing left for a worker that isn't there */
    EXPECT_FALSE(worker_running(&f.worker));
    EXPECT_EQ(f.request(2), WORKER_START_FAILED); /* still no memory: still nothing queued */
    EXPECT_TRUE(f.queue.empty());
    f.start_refused = false;
    EXPECT_EQ(f.request(3), WORKER_STARTED);
    EXPECT_EQ(f.starts, 1);
    EXPECT_EQ(f.queue.size(), 1u);
    EXPECT_EQ(f.queue.front(), 3);
}

TEST(full_queue_drops_the_request)
{
    fake_worker f;
    EXPECT_EQ(f.request(1), WORKER_STARTED);
    EXPECT_EQ(f.request(2), WORKER_POSTED);
    EXPECT_EQ(f.request(3), WORKER_QUEUE_FULL);   /* the worker has taken none yet */
    EXPECT_EQ(f.queue.size(), 2u);
    EXPECT_EQ(f.starts, 1);
    EXPECT_TRUE(worker_running(&f.worker));
}

TEST(stop_deletes_the_worker_and_drops_what_is_queued)
{
    fake_worker f;
    f.request(1);
    f.request(2);
    EXPECT_TRUE(worker_stop(&f.worker));
    EXPECT_EQ(f.deletes, 1);
    EXPECT_TRUE(f.queue.empty());
    EXPECT_FALSE(worker_running(&f.worker));
    EXPECT_FALSE(worker_stop(&f.worker));         /* a second stop has nothing to delete */
    EXPECT_EQ(f.deletes, 1);
    EXPECT_EQ(f.request(3), WORKER_STARTED);      /* when sleep returns, audio works again */
    EXPECT_EQ(f.starts, 2);
    EXPECT_EQ(f.queue.front(), 3);
}

TEST(stop_without_a_worker_deletes_nothing)
{
    fake_worker f;
    EXPECT_FALSE(worker_stop(&f.worker));
    EXPECT_EQ(f.deletes, 0);
    EXPECT_FALSE(worker_running(&f.worker));
}

TEST(stop_leaves_a_worker_that_decided_to_exit_alone)
{
    fake_worker f;
    int message = 0;
    f.request(1);
    f.take(&message);
    EXPECT_TRUE(worker_idle_exit(&f.worker));     /* it deletes its own task */
    EXPECT_FALSE(worker_stop(&f.worker));
    EXPECT_EQ(f.deletes, 0);
}

TEST(stop_after_a_failed_start_leaves_nothing_behind)
{
    fake_worker f;
    f.start_refused = true;
    f.request(1);
    EXPECT_FALSE(worker_stop(&f.worker));
    EXPECT_EQ(f.deletes, 0);
    EXPECT_TRUE(f.queue.empty());
    f.start_refused = false;
    EXPECT_EQ(f.request(2), WORKER_STARTED);
}

/* Music that is still being opened: a stop finds an empty queue, and must not take it for silence. */
TEST(taken_request_counts_as_work_until_it_is_finished)
{
    fake_worker f;
    int message = 0;
    f.request(1);
    EXPECT_FALSE(worker_is_working(&f.worker));   /* only queued: it can still be dropped */
    EXPECT_TRUE(worker_take(&f.worker, &message));
    EXPECT_EQ(message, 1);
    EXPECT_TRUE(f.queue.empty());
    EXPECT_TRUE(worker_is_working(&f.worker));
    f.request(2);
    worker_finished(&f.worker);
    EXPECT_FALSE(worker_is_working(&f.worker));
    EXPECT_TRUE(worker_take(&f.worker, &message));
    EXPECT_EQ(message, 2);
    EXPECT_TRUE(worker_is_working(&f.worker));
}

TEST(request_dropped_before_the_worker_takes_it_is_no_work)
{
    fake_worker f;
    int message = 0;
    f.request(1);
    f.queue.clear();                              /* a stop, after the worker saw the request */
    EXPECT_FALSE(worker_take(&f.worker, &message));
    EXPECT_FALSE(worker_is_working(&f.worker));
}

TEST(stop_ends_the_work_too)
{
    fake_worker f;
    int message = 0;
    f.request(1);
    worker_take(&f.worker, &message);
    EXPECT_TRUE(worker_stop(&f.worker));
    EXPECT_FALSE(worker_is_working(&f.worker));
}

TEST(the_fake_reports_a_call_made_without_the_lock)
{
    fake_worker f;
    int message = 1;
    f.platform.post(f.platform.context, &message);   /* what worker_state must never do */
    EXPECT_EQ(f.lock_misuses, 1);
    f.lock_misuses = 0;                              /* so its destructor's check passes */
}

#endif /* LIFECYCLE_HOST_TEST */
