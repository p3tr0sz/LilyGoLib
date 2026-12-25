#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  lifecycle_test_background_jobs.cpp
 * @brief Host tests for background_jobs: a cap on worker tasks, with waiting jobs never dropped.
 */
#include "host_test.h"

#include "../lifecycle/background_jobs.h"

#include <atomic>
#include <thread>
#include <vector>

static void nothing(void *) {}

static background_job_t job(int id)
{
    static int ids[64];
    ids[id] = id;
    return background_job_t{ nothing, &ids[id] };
}

static int id_of(const background_job_t &j) { return *(int *)j.arg; }

TEST(jobs_first_job_takes_a_worker)
{
    background_jobs_t jobs;
    background_jobs_init(&jobs, 2);
    EXPECT_TRUE(background_jobs_add(&jobs, job(1)));
    EXPECT_TRUE(background_jobs_workers(&jobs) == 1);
    EXPECT_TRUE(background_jobs_waiting(&jobs) == 0);
}

TEST(jobs_past_the_cap_wait)
{
    background_jobs_t jobs;
    background_jobs_init(&jobs, 2);
    EXPECT_TRUE(background_jobs_add(&jobs, job(1)));
    EXPECT_TRUE(background_jobs_add(&jobs, job(2)));
    EXPECT_FALSE(background_jobs_add(&jobs, job(3)));
    EXPECT_TRUE(background_jobs_workers(&jobs) == 2);
    EXPECT_TRUE(background_jobs_waiting(&jobs) == 1);
}

TEST(jobs_a_finished_worker_runs_the_waiting_job_oldest_first)
{
    background_jobs_t jobs;
    background_jobs_init(&jobs, 1);
    EXPECT_TRUE(background_jobs_add(&jobs, job(1)));
    EXPECT_FALSE(background_jobs_add(&jobs, job(2)));
    EXPECT_FALSE(background_jobs_add(&jobs, job(3)));
    background_job_t next = {};
    EXPECT_TRUE(background_jobs_next(&jobs, &next));
    EXPECT_TRUE(id_of(next) == 2);
    EXPECT_TRUE(background_jobs_next(&jobs, &next));
    EXPECT_TRUE(id_of(next) == 3);
    EXPECT_TRUE(background_jobs_workers(&jobs) == 1);
}

TEST(jobs_a_worker_with_nothing_waiting_gives_its_place_back)
{
    background_jobs_t jobs;
    background_jobs_init(&jobs, 1);
    EXPECT_TRUE(background_jobs_add(&jobs, job(1)));
    background_job_t next = {};
    EXPECT_FALSE(background_jobs_next(&jobs, &next));
    EXPECT_TRUE(background_jobs_workers(&jobs) == 0);
    EXPECT_TRUE(background_jobs_add(&jobs, job(2)));
}

TEST(jobs_a_failed_start_keeps_the_job_for_a_retry)
{
    background_jobs_t jobs;
    background_jobs_init(&jobs, 2);
    EXPECT_TRUE(background_jobs_add(&jobs, job(1)));
    background_jobs_start_failed(&jobs, job(1));
    EXPECT_TRUE(background_jobs_workers(&jobs) == 0);
    EXPECT_TRUE(background_jobs_waiting(&jobs) == 1);
    background_job_t again = {};
    EXPECT_TRUE(background_jobs_retry(&jobs, &again));
    EXPECT_TRUE(id_of(again) == 1);
    EXPECT_TRUE(background_jobs_workers(&jobs) == 1);
    EXPECT_TRUE(background_jobs_waiting(&jobs) == 0);
}

TEST(jobs_a_failed_start_goes_back_to_the_front)
{
    background_jobs_t jobs;
    background_jobs_init(&jobs, 1);
    EXPECT_TRUE(background_jobs_add(&jobs, job(1)));
    EXPECT_FALSE(background_jobs_add(&jobs, job(2)));
    background_jobs_start_failed(&jobs, job(1));
    background_job_t again = {};
    EXPECT_TRUE(background_jobs_retry(&jobs, &again));
    EXPECT_TRUE(id_of(again) == 1);
}

TEST(jobs_a_new_job_does_not_jump_the_wait)
{
    background_jobs_t jobs;
    background_jobs_init(&jobs, 1);
    EXPECT_TRUE(background_jobs_add(&jobs, job(1)));
    background_jobs_start_failed(&jobs, job(1));           /* place free, job 1 waits */
    EXPECT_FALSE(background_jobs_add(&jobs, job(2)));       /* waits behind job 1 */
    background_job_t again = {};
    EXPECT_TRUE(background_jobs_retry(&jobs, &again));
    EXPECT_TRUE(id_of(again) == 1);
}

TEST(jobs_retry_does_nothing_when_no_job_waits_or_no_place_is_free)
{
    background_jobs_t jobs;
    background_jobs_init(&jobs, 1);
    background_job_t out = {};
    EXPECT_FALSE(background_jobs_retry(&jobs, &out));
    EXPECT_TRUE(background_jobs_add(&jobs, job(1)));
    EXPECT_FALSE(background_jobs_add(&jobs, job(2)));
    EXPECT_FALSE(background_jobs_retry(&jobs, &out));       /* the one worker is busy */
    EXPECT_TRUE(background_jobs_waiting(&jobs) == 1);
}

/* Real threads: many producers, workers started as the block asks. Every job runs once and the
 * number of workers alive at once never passes the cap. */
namespace {
struct pool_t {
    background_jobs_t jobs;
    std::atomic<int> ran{0}, alive{0}, peak{0};
    std::mutex threads_lock;
    std::vector<std::thread> threads;
};
pool_t *s_pool;

void counted(void *) { s_pool->ran++; }

void worker(background_job_t first)
{
    int now = ++s_pool->alive;
    int peak = s_pool->peak.load();
    while (now > peak && !s_pool->peak.compare_exchange_weak(peak, now)) {}
    background_job_t j = first;
    do {
        j.run(j.arg);
        std::this_thread::yield();
    } while (background_jobs_next(&s_pool->jobs, &j));
    --s_pool->alive;
}
}

TEST(jobs_under_threads_every_job_runs_once_within_the_cap)
{
    pool_t pool;
    s_pool = &pool;
    background_jobs_init(&pool.jobs, 2);
    const int producers = 4, each = 200;
    std::vector<std::thread> makers;
    for (int p = 0; p < producers; p++) {
        makers.emplace_back([&pool] {
            for (int i = 0; i < each; i++) {
                background_job_t j{ counted, nullptr };
                if (background_jobs_add(&pool.jobs, j)) {
                    std::lock_guard<std::mutex> lk(pool.threads_lock);
                    pool.threads.emplace_back(worker, j);
                }
            }
        });
    }
    for (auto &m : makers) m.join();
    for (;;) {
        std::vector<std::thread> batch;
        {
            std::lock_guard<std::mutex> lk(pool.threads_lock);
            batch.swap(pool.threads);
        }
        if (batch.empty()) break;
        for (auto &t : batch) t.join();
    }
    EXPECT_TRUE(pool.ran == producers * each);
    EXPECT_TRUE(pool.peak <= 2);
    EXPECT_TRUE(background_jobs_workers(&pool.jobs) == 0);
    EXPECT_TRUE(background_jobs_waiting(&pool.jobs) == 0);
    s_pool = nullptr;
}

#endif /* LIFECYCLE_HOST_TEST */
