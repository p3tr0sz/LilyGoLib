#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  sim_psram_blocks_test.cpp
 * @brief Host tests for the blocks of the simulator's PSRAM. The address sanitizer sees whoever writes past one.
 */
#include "services/memory/sim_psram_blocks.h"
#include "tools/host_test.h"

#include <cstring>
#include <thread>
#include <vector>

namespace {

/* All of it in one piece, and what LVGL would take of it. */
struct Fixture {
    explicit Fixture(uint32_t free) : psram(free, free) {}
    SimPsram psram;
    SimPsramBlocks blocks{psram};
};

bool is_all(const void *block, unsigned char value, size_t bytes)
{
    const unsigned char *const at = static_cast<const unsigned char *>(block);
    for (size_t i = 0; i < bytes; i++) {
        if (at[i] != value) return false;
    }
    return true;
}

}   // namespace

TEST(sim_blocks_can_be_filled_and_are_taken_off_the_psram)
{
    Fixture sim(1000);
    void *const block = sim.blocks.take(100);
    memset(block, 1, 100);
    EXPECT_EQ(sim.psram.free(), 900u);
    EXPECT_EQ(sim.blocks.count(), 1u);
    EXPECT_EQ(sim.blocks.bytes(), 100u);
    sim.blocks.give_back(block);
    EXPECT_EQ(sim.psram.free(), 1000u);
    EXPECT_EQ(sim.blocks.count(), 0u);
    EXPECT_EQ(sim.blocks.bytes(), 0u);
}

TEST(sim_blocks_are_aligned_for_every_type_whatever_their_size)
{
    Fixture sim(100000);
    std::vector<void *> taken;
    for (size_t bytes = 1; bytes <= 100; bytes++) {
        taken.push_back(sim.blocks.take(bytes));
        EXPECT_EQ((uintptr_t)taken.back() % alignof(std::max_align_t), 0u);
    }
    for (void *&block : taken) {
        block = sim.blocks.resize(block, 301);
        EXPECT_EQ((uintptr_t)block % alignof(std::max_align_t), 0u);
    }
    for (void *block : taken) sim.blocks.give_back(block);
    EXPECT_EQ(sim.psram.free(), 100000u);
}

TEST(sim_blocks_are_refused_without_room_and_nothing_is_taken)
{
    Fixture sim(1000);
    EXPECT_TRUE(sim.blocks.take(1001) == nullptr);
    EXPECT_TRUE(sim.blocks.take(SIZE_MAX) == nullptr);
    EXPECT_TRUE(sim.blocks.take(SIZE_MAX - 3) == nullptr);
    EXPECT_EQ(sim.psram.free(), 1000u);
    EXPECT_EQ(sim.blocks.count(), 0u);
    void *const all = sim.blocks.take(1000);
    EXPECT_TRUE(all != nullptr);
    EXPECT_TRUE(sim.blocks.take(1) == nullptr);
    sim.blocks.give_back(all);
    EXPECT_EQ(sim.psram.free(), 1000u);
}

TEST(sim_blocks_nothing_asked_for_is_nothing_given)
{
    Fixture sim(1000);
    EXPECT_TRUE(sim.blocks.take(0) == nullptr);
    EXPECT_TRUE(sim.blocks.resize(nullptr, 0) == nullptr);
    EXPECT_EQ(sim.blocks.count(), 0u);
    sim.blocks.give_back(nullptr);
    EXPECT_EQ(sim.blocks.count(), 0u);
    EXPECT_EQ(sim.psram.free(), 1000u);
}

TEST(sim_blocks_resized_to_nothing_are_given_back)
{
    Fixture sim(1000);
    EXPECT_TRUE(sim.blocks.resize(sim.blocks.take(100), 0) == nullptr);
    EXPECT_EQ(sim.blocks.count(), 0u);
    EXPECT_EQ(sim.psram.free(), 1000u);
}

TEST(sim_blocks_resize_without_a_block_takes_one)
{
    Fixture sim(1000);
    void *const block = sim.blocks.resize(nullptr, 40);
    memset(block, 1, 40);
    EXPECT_EQ(sim.blocks.count(), 1u);
    EXPECT_EQ(sim.psram.free(), 960u);
    EXPECT_TRUE(sim.blocks.resize(nullptr, 961) == nullptr);
    sim.blocks.give_back(block);
}

TEST(sim_blocks_grow_in_place_up_to_a_multiple_of_4_even_with_nothing_left)
{
    Fixture sim(8);
    void *const block = sim.blocks.take(5);
    EXPECT_EQ(sim.psram.free(), 0u);
    memset(block, 7, 5);
    EXPECT_TRUE(sim.blocks.resize(block, 8) == block);
    EXPECT_TRUE(is_all(block, 7, 5));
    memset(block, 7, 8);
    EXPECT_EQ(sim.psram.free(), 0u);
    EXPECT_TRUE(sim.blocks.resize(block, 9) == nullptr);
    sim.blocks.give_back(block);
    EXPECT_EQ(sim.psram.free(), 8u);
}

TEST(sim_blocks_that_move_keep_what_is_in_them)
{
    Fixture sim(1000);
    void *block = sim.blocks.take(100);
    memset(block, 7, 100);
    block = sim.blocks.resize(block, 900);
    EXPECT_TRUE(is_all(block, 7, 100));
    memset(block, 8, 900);
    EXPECT_EQ(sim.blocks.count(), 1u);
    EXPECT_EQ(sim.blocks.bytes(), 900u);
    EXPECT_EQ(sim.psram.free(), 100u);
    sim.blocks.give_back(block);
    EXPECT_EQ(sim.psram.free(), 1000u);
}

TEST(sim_blocks_need_room_for_both_while_they_move)
{
    Fixture sim(1000);
    void *block = sim.blocks.take(100);
    memset(block, 7, 100);
    EXPECT_TRUE(sim.blocks.resize(block, 901) == nullptr);      /* 904, and 900 are left */
    EXPECT_TRUE(sim.blocks.resize(block, SIZE_MAX) == nullptr);
    EXPECT_TRUE(is_all(block, 7, 100));                         /* as it was, and still the caller's */
    EXPECT_EQ(sim.blocks.count(), 1u);
    EXPECT_EQ(sim.blocks.bytes(), 100u);
    EXPECT_EQ(sim.psram.free(), 900u);
    sim.blocks.give_back(block);
    EXPECT_EQ(sim.psram.free(), 1000u);
}

TEST(sim_blocks_shrink_in_place_and_give_the_rest_back)
{
    Fixture sim(1000);
    void *const block = sim.blocks.take(1000);
    memset(block, 7, 1000);
    EXPECT_TRUE(sim.blocks.resize(block, 10) == block);
    EXPECT_TRUE(is_all(block, 7, 10));
    EXPECT_EQ(sim.psram.free(), 988u);
    EXPECT_EQ(sim.blocks.bytes(), 12u);
    void *const again = sim.blocks.resize(block, 500);          /* the room it had is gone */
    EXPECT_TRUE(again != block);
    EXPECT_TRUE(is_all(again, 7, 10));
    EXPECT_EQ(sim.psram.free(), 500u);
    sim.blocks.give_back(again);
    EXPECT_EQ(sim.psram.free(), 1000u);
    EXPECT_EQ(sim.blocks.bytes(), 0u);
}

/* Each goes back to where it came from, also after it moved from one to the other. */
TEST(sim_blocks_leave_no_trace_in_the_small_and_the_large_pieces)
{
    static constexpr uint32_t LARGE = 100000, SMALL = 20000;
    SimPsram psram(LARGE + SMALL, LARGE);
    SimPsramBlocks blocks(psram);
    std::vector<void *> taken;
    for (int i = 0; i < 40; i++) taken.push_back(blocks.take(i % 4 ? 300 : 6000));
    EXPECT_EQ(blocks.count(), 40u);
    for (int i = 0; i < 40; i += 5) taken[i] = blocks.resize(taken[i], i % 2 ? 7000 : 200);
    EXPECT_EQ(blocks.count(), 40u);
    for (void *block : taken) blocks.give_back(block);
    EXPECT_EQ(blocks.count(), 0u);
    EXPECT_EQ(blocks.bytes(), 0u);
    EXPECT_EQ(psram.free(), LARGE + SMALL);
    EXPECT_EQ(psram.largest(), LARGE);
}

/* Small blocks and large ones, which move from one to the other and back. */
TEST(sim_blocks_of_several_threads_leave_no_trace_either)
{
    static constexpr uint32_t LARGE = 100000, SMALL = 20000;
    SimPsram psram(LARGE + SMALL, LARGE);
    SimPsramBlocks blocks(psram);
    std::atomic<int> refused{0};
    const auto take_and_give_back = [&] {
        for (int i = 0; i < 5000; i++) {
            void *block = blocks.take(300);
            for (const size_t bytes : { 6000, 200 }) {
                void *const resized = blocks.resize(block, bytes);
                if (resized) block = resized;
                else refused++;
            }
            blocks.give_back(block);
        }
    };
    std::thread second(take_and_give_back), third(take_and_give_back);
    take_and_give_back();
    second.join();
    third.join();
    EXPECT_EQ(refused, 0);
    EXPECT_EQ(blocks.count(), 0u);
    EXPECT_EQ(blocks.bytes(), 0u);
    EXPECT_EQ(psram.free(), LARGE + SMALL);
    EXPECT_EQ(psram.largest(), LARGE);
}

#endif /* LIFECYCLE_HOST_TEST */
