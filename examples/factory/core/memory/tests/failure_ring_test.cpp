#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  failure_ring_test.cpp
 * @brief Host tests for FailureRing: order, a full ring, long names, and writers on several threads.
 */
#include "tools/host_test.h"

#include "allocation_control.h"
#include "core/memory/failure_ring.h"

#include <atomic>
#include <cstdint>
#include <cstdlib>
#include <memory>
#include <string>
#include <thread>
#include <vector>

TEST(ring_gives_failures_back_in_order_with_everything_they_said)
{
    FailureRing ring;
    AllocationFailure failure;
    EXPECT_FALSE(ring.take(failure));
    ring.record(4096, 0x804, "heap_caps_malloc", "wifi", 1200);
    ring.record(64, 0x1000, "heap_caps_calloc", "loopTask", 1300);

    EXPECT_TRUE(ring.take(failure));
    EXPECT_EQ(failure.size, 4096u);
    EXPECT_EQ(failure.caps, 0x804u);
    EXPECT_STREQ(failure.function, "heap_caps_malloc");
    EXPECT_STREQ(failure.task, "wifi");
    EXPECT_EQ(failure.uptime_ms, 1200u);
    EXPECT_TRUE(ring.take(failure));
    EXPECT_STREQ(failure.task, "loopTask");
    EXPECT_FALSE(ring.take(failure));
}

TEST(ring_copies_the_task_name_and_cuts_a_long_one)
{
    FailureRing ring;
    char task[] = "a_task_name_of_more_than_sixteen";
    ring.record(1, 0, "malloc", task, 0);
    task[0] = 'X';
    AllocationFailure failure;
    EXPECT_TRUE(ring.take(failure));
    EXPECT_STREQ(failure.task, "a_task_name_of_");
}

TEST(ring_takes_missing_names)
{
    FailureRing ring;
    ring.record(1, 0, nullptr, nullptr, 0);
    AllocationFailure failure;
    EXPECT_TRUE(ring.take(failure));
    EXPECT_STREQ(failure.function, "");
    EXPECT_STREQ(failure.task, "");
}

TEST(ring_holds_exactly_its_slots_without_dropping)
{
    FailureRing ring;
    for (size_t i = 0; i < FailureRing::kSlots; i++) ring.record(i, 0, "malloc", "t", 0);
    EXPECT_EQ(ring.dropped(), 0u);
    AllocationFailure failure;
    for (size_t i = 0; i < FailureRing::kSlots; i++) {
        EXPECT_TRUE(ring.take(failure));
        EXPECT_EQ(failure.size, i);
    }
    EXPECT_FALSE(ring.take(failure));
}

TEST(one_failure_too_many_drops_the_oldest_and_keeps_the_order)
{
    FailureRing ring;
    for (size_t i = 0; i <= FailureRing::kSlots; i++) ring.record(i, 0, "malloc", "t", 0);
    EXPECT_EQ(ring.dropped(), 1u);
    AllocationFailure failure;
    for (size_t i = 1; i <= FailureRing::kSlots; i++) {
        EXPECT_TRUE(ring.take(failure));
        EXPECT_EQ(failure.size, i);
    }
    EXPECT_FALSE(ring.take(failure));
}

TEST(ring_goes_on_after_many_rounds_of_overflow)
{
    FailureRing ring;
    AllocationFailure failure;
    for (size_t i = 0; i < 1000; i++) ring.record(i, 0, "malloc", "t", 0);
    EXPECT_EQ(ring.dropped(), 1000 - FailureRing::kSlots);
    while (ring.take(failure)) {}
    EXPECT_EQ(failure.size, 999u);
    ring.record(5, 0, "malloc", "t", 0);
    EXPECT_TRUE(ring.take(failure));
    EXPECT_EQ(failure.size, 5u);
}

TEST(ring_keeps_requests_of_nothing_and_of_everything)
{
    FailureRing ring;
    ring.record(0, 0, "malloc", "", 0);
    ring.record(SIZE_MAX, UINT32_MAX, "malloc", "t", UINT32_MAX);
    AllocationFailure failure;
    EXPECT_TRUE(ring.take(failure));
    EXPECT_EQ(failure.size, 0u);
    EXPECT_TRUE(ring.take(failure));
    EXPECT_EQ(failure.size, SIZE_MAX);
    EXPECT_EQ(failure.caps, UINT32_MAX);
    EXPECT_EQ(failure.uptime_ms, UINT32_MAX);
}

/* It runs inside the malloc() that failed. */
TEST(recording_a_failure_allocates_nothing_even_when_full)
{
    FailureRing ring;
    const AllocationCount allocations;
    for (size_t i = 0; i < 3 * FailureRing::kSlots; i++) ring.record(i, 0, "malloc", "a_task_name_too_long", 0);
    const size_t made = allocations.so_far();
    EXPECT_EQ(made, 0u);

    void *volatile block = malloc(10);   /* the count does see an allocation; volatile, or it is optimised away */
    free(block);
    EXPECT_EQ(allocations.so_far(), 1u);
}

/* Each entry says the same thing three ways, so a half-written or mixed one shows. */
TEST(writers_on_several_threads_lose_and_mix_nothing)
{
    constexpr uint32_t kWriters = 4, kEach = 20000;
    const auto ring = std::make_unique<FailureRing>();
    std::atomic<uint32_t> writing{kWriters};
    std::vector<std::thread> writers;
    for (uint32_t w = 0; w < kWriters; w++) {
        writers.emplace_back([&, w] {
            const std::string task = "writer" + std::to_string(w);
            for (uint32_t i = 1; i <= kEach; i++) {
                ring->record(w * kEach + i, ~(w * kEach + i), "malloc", task.c_str(), i);
                if (i % 64 == 0) std::this_thread::yield();
            }
            writing--;
        });
    }

    uint32_t taken = 0, broken = 0, out_of_order = 0;
    std::vector<uint32_t> last(kWriters, 0);
    AllocationFailure failure;
    const auto look_at = [&] {
        taken++;
        const uint32_t w = (uint32_t)(failure.size - 1) / kEach;
        if (w >= kWriters || failure.caps != ~(uint32_t)failure.size || failure.uptime_ms != failure.size - w * kEach ||
                failure.task != "writer" + std::to_string(w)) {
            broken++;
            return;
        }
        if (failure.uptime_ms <= last[w]) out_of_order++;      /* also an entry taken twice */
        last[w] = failure.uptime_ms;
    };
    while (writing > 0) {
        if (ring->take(failure)) look_at();
    }
    for (std::thread &writer : writers) writer.join();
    while (ring->take(failure)) look_at();

    EXPECT_EQ(broken, 0u);
    EXPECT_EQ(out_of_order, 0u);
    EXPECT_TRUE(taken > FailureRing::kSlots);
    EXPECT_EQ(taken + ring->dropped(), kWriters * kEach);
}

#endif /* LIFECYCLE_HOST_TEST */
