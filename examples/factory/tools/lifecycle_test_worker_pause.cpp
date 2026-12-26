#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  lifecycle_test_worker_pause.cpp
 * @brief Host tests for the pause of a worker, one step at a time: requests are refused, the worker leaves when it is done
 *        with its message, and a pause that is given up leaves it as it was. Real threads:
 *        lifecycle_test_worker_state_threads.cpp.
 */
#include "host_test.h"
#include "lifecycle_test_worker_fake.h"

namespace {

const int WAKE_UP = -1;

}  // namespace

TEST(worker_that_waits_is_woken_and_leaves)
{
    fake_worker f;
    int message = 0;
    f.request(1);
    f.take(&message);
    EXPECT_FALSE(worker_has_to_leave(&f.worker));
    worker_pause(&f.worker, &WAKE_UP);
    EXPECT_TRUE(worker_running(&f.worker));       /* it is still in its wait */
    EXPECT_TRUE(f.take(&message));
    EXPECT_EQ(message, WAKE_UP);
    EXPECT_TRUE(worker_has_to_leave(&f.worker));
    EXPECT_FALSE(worker_running(&f.worker));
    EXPECT_EQ(f.deletes, 0);                      /* it ends its task itself */
}

TEST(what_is_queued_when_the_pause_begins_is_dropped)
{
    fake_worker f;
    f.request(1);
    f.request(2);                                 /* the queue is full: the wake-up needs room */
    worker_pause(&f.worker, &WAKE_UP);
    EXPECT_EQ(f.queue.size(), 1u);
    EXPECT_EQ(f.queue.front(), WAKE_UP);
    EXPECT_TRUE(worker_has_to_leave(&f.worker));
    EXPECT_TRUE(f.queue.empty());                 /* or the next worker would find it */
}

TEST(requests_are_refused_during_the_pause_and_start_a_worker_after_it)
{
    fake_worker f;
    worker_pause(&f.worker, &WAKE_UP);
    EXPECT_TRUE(f.queue.empty());                 /* nobody to wake */
    EXPECT_EQ(f.request(1), WORKER_PAUSED);
    EXPECT_EQ(f.starts, 0);
    EXPECT_TRUE(f.queue.empty());
    worker_resume(&f.worker);
    EXPECT_EQ(f.request(2), WORKER_STARTED);
    EXPECT_EQ(f.queue.front(), 2);
}

TEST(worker_that_is_busy_when_the_pause_is_given_up_goes_on)
{
    fake_worker f;
    int message = 0;
    f.request(1);
    f.take(&message);                             /* a long sound */
    worker_pause(&f.worker, &WAKE_UP);
    EXPECT_TRUE(worker_running(&f.worker));
    worker_resume(&f.worker);                     /* not in time */
    EXPECT_FALSE(worker_has_to_leave(&f.worker)); /* its late end changes nothing */
    EXPECT_EQ(f.request(2), WORKER_POSTED);
    EXPECT_TRUE(f.take(&message));
    EXPECT_EQ(message, WAKE_UP);                  /* no work in it */
    EXPECT_TRUE(f.take(&message));
    EXPECT_EQ(message, 2);
    EXPECT_EQ(f.starts, 1);
}

TEST(deep_sleep_during_a_pause_does_not_end_it)
{
    fake_worker f;
    f.request(1);
    worker_pause(&f.worker, &WAKE_UP);
    EXPECT_TRUE(worker_stop(&f.worker));
    EXPECT_EQ(f.request(2), WORKER_PAUSED);
    worker_resume(&f.worker);
    EXPECT_EQ(f.request(3), WORKER_STARTED);
}

#endif /* LIFECYCLE_HOST_TEST */
