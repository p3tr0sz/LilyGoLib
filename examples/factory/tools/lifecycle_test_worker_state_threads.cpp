#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  lifecycle_test_worker_state_threads.cpp
 * @brief worker_state under real threads: two producers make requests while worker threads start,
 *        run out of work, exit and start again. Every request that was queued is taken once.
 *
 * The worker idles out after 200 us and the producers pause 0-400 us between requests, so requests
 * keep landing around the moment a worker decides to exit.
 */
#include "host_test.h"

#include "../lifecycle/worker_state.h"

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <deque>
#include <mutex>
#include <random>
#include <thread>
#include <vector>

namespace {

struct threaded_worker {
    worker_platform_t platform;
    worker_state_t worker;
    std::mutex decisions;                    /* worker_state's lock */
    std::mutex queue_mutex;                  /* the queue's own, as a FreeRTOS queue has */
    std::condition_variable queue_changed;
    std::deque<int> queue;
    std::thread task;                        /* the latest worker thread */
    std::atomic<int> starts{0}, exits{0}, taken{0}, deletes{0};

    threaded_worker();
    ~threaded_worker()
    {
        if (task.joinable()) task.join();
    }

    /* Waits up to the idle time for a message, which stays in the queue. */
    bool wait_for_a_message()
    {
        std::unique_lock<std::mutex> lock(queue_mutex);
        return queue_changed.wait_for(lock, std::chrono::microseconds(200), [this] { return !queue.empty(); });
    }
};

threaded_worker *worker_of(void *context)
{
    return (threaded_worker *)context;
}

void worker_task(threaded_worker *t)
{
    int message = 0;
    for (;;) {
        if (worker_has_to_leave(&t->worker)) break;
        if (t->wait_for_a_message()) {
            if (!worker_take(&t->worker, &message)) continue;
            t->taken++;
            worker_finished(&t->worker);
        } else if (worker_idle_exit(&t->worker)) {
            break;
        }
    }
    t->exits++;
}

void lock_decisions(void *context) { worker_of(context)->decisions.lock(); }
void unlock_decisions(void *context) { worker_of(context)->decisions.unlock(); }

bool start_task(void *context)
{
    threaded_worker *t = worker_of(context);
    /* Safe to join under the lock: start_task only runs when no worker runs, so the previous
     * thread has already decided to exit and needs the lock no more. */
    if (t->task.joinable()) t->task.join();
    t->task = std::thread(worker_task, t);
    t->starts++;
    return true;
}

void delete_task(void *context) { worker_of(context)->deletes++; }   /* this test never stops */

bool post(void *context, const void *message)
{
    threaded_worker *t = worker_of(context);
    std::lock_guard<std::mutex> lock(t->queue_mutex);
    if (t->queue.size() >= 2) return false;
    t->queue.push_back(*(const int *)message);
    t->queue_changed.notify_one();
    return true;
}

bool take(void *context, void *message)
{
    threaded_worker *t = worker_of(context);
    std::lock_guard<std::mutex> lock(t->queue_mutex);
    if (t->queue.empty()) return false;
    *(int *)message = t->queue.front();
    t->queue.pop_front();
    return true;
}

size_t queued(void *context)
{
    threaded_worker *t = worker_of(context);
    std::lock_guard<std::mutex> lock(t->queue_mutex);
    return t->queue.size();
}

void drop_queued(void *context)
{
    threaded_worker *t = worker_of(context);
    std::lock_guard<std::mutex> lock(t->queue_mutex);
    t->queue.clear();
}

threaded_worker::threaded_worker()
{
    platform = { lock_decisions, unlock_decisions, start_task, delete_task,
                 post, take, queued, drop_queued, this };
    worker = WORKER_STATE_STOPPED(&platform);
}

/* `count` requests; a full queue is tried again after the pause. */
void produce(threaded_worker *t, int count, unsigned seed, std::atomic<int> *queued_requests)
{
    std::minstd_rand random(seed);
    for (int sent = 0; sent < count;) {
        const worker_request_result_t result = worker_request(&t->worker, &sent);
        if (result == WORKER_POSTED || result == WORKER_STARTED) {
            (*queued_requests)++;
            sent++;
        }
        std::this_thread::sleep_for(std::chrono::microseconds(random() % 400));
    }
}

/* Waits (up to 5 s) until every queued request was taken and the worker has exited. */
bool settles(threaded_worker *t, const std::atomic<int> &queued_requests)
{
    for (int i = 0; i < 5000; i++) {
        if (t->taken == queued_requests && !worker_running(&t->worker)) return true;
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    return false;
}

}  // namespace

TEST(no_request_is_lost_while_workers_come_and_go)
{
    threaded_worker t;
    std::atomic<int> queued_requests{0};
    for (int round = 0; round < 2; round++) {       /* round 2 starts after round 1's worker left */
        std::thread a(produce, &t, 200, 11u + round, &queued_requests);
        std::thread b(produce, &t, 200, 29u + round, &queued_requests);
        a.join();
        b.join();
        EXPECT_TRUE(settles(&t, queued_requests));
    }
    if (t.task.joinable()) t.task.join();
    EXPECT_EQ(queued_requests.load(), 800);
    EXPECT_EQ(t.taken.load(), queued_requests.load());   /* none lost, none taken twice */
    EXPECT_TRUE(t.starts >= 2);
    EXPECT_EQ(t.exits.load(), t.starts.load());          /* every worker left by itself */
    EXPECT_EQ(t.deletes.load(), 0);
    EXPECT_TRUE(t.queue.empty());
}

TEST(no_worker_runs_during_a_pause_while_others_make_requests)
{
    threaded_worker t;
    std::atomic<int> refused{0};
    std::atomic<bool> stop{false};
    std::vector<std::thread> producers;
    for (unsigned seed = 1; seed <= 2; seed++) {
        producers.emplace_back([&t, &refused, &stop, seed] {
            std::minstd_rand random(seed);
            for (int message = 0; !stop; message++) {
                if (worker_request(&t.worker, &message) == WORKER_PAUSED) refused++;
                std::this_thread::sleep_for(std::chrono::microseconds(random() % 100));
            }
        });
    }
    const int wake_up = -1;
    for (int round = 0; round < 100; round++) {
        worker_pause(&t.worker, &wake_up);
        while (worker_running(&t.worker)) std::this_thread::yield();
        const int starts = t.starts;
        std::this_thread::sleep_for(std::chrono::microseconds(200));
        EXPECT_EQ(t.starts.load(), starts);
        EXPECT_FALSE(worker_running(&t.worker));
        EXPECT_TRUE(t.queue.empty());
        worker_resume(&t.worker);
        std::this_thread::sleep_for(std::chrono::microseconds(200));
    }
    stop = true;
    for (auto &producer : producers) producer.join();
    if (t.task.joinable()) t.task.join();
    EXPECT_TRUE(refused > 0);
    EXPECT_TRUE(t.starts > 1);                  /* it plays again after a pause */
    EXPECT_EQ(t.exits.load(), t.starts.load());
}

#endif /* LIFECYCLE_HOST_TEST */
