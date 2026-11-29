/**
 * @file  lifecycle_test_worker_fake.h
 * @brief A worker_state platform in one thread, for the host tests: the queue is a deque of ints,
 *        the task calls only count, and the lock records misuse (a "lock held" call made without
 *        it, or the lock taken twice). Its destructor fails the test on any misuse.
 */
#pragma once

#include "../lifecycle/worker_state.h"

#include <deque>

struct fake_worker {
    worker_platform_t platform;
    worker_state_t worker;
    std::deque<int> queue;
    size_t capacity = 2;
    bool start_refused = false;   /* start_task fails while set, as with no memory for the stack */
    bool locked = false;
    int lock_misuses = 0;
    int starts = 0;
    int deletes = 0;

    fake_worker();
    ~fake_worker();

    worker_request_result_t request(int message) { return worker_request(&worker, &message); }

    /* The worker's receive: the oldest message. Like a real queue, it needs no lock. */
    bool take(int *message);
};
