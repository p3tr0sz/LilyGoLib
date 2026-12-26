#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  sim_psram_test.cpp
 * @brief Host tests for the figures of the simulator's PSRAM.
 */
#include "services/memory/sim_psram.h"
#include "tools/host_test.h"

#include <thread>

using Place = SimPsram::Place;
static constexpr uint32_t SMALL = SimPsram::SMALL_BLOCK;

TEST(sim_psram_gives_what_is_in_one_piece_and_no_byte_more)
{
    SimPsram psram(100000, 100000);
    EXPECT_FALSE(psram.has_room(100001));
    EXPECT_TRUE(psram.take(100001) == Place::Nowhere);
    EXPECT_EQ(psram.free(), 100000u);
    EXPECT_TRUE(psram.has_room(100000));
    EXPECT_TRUE(psram.take(100000) == Place::LargePiece);
    EXPECT_EQ(psram.free(), 0u);
    EXPECT_EQ(psram.largest(), 0u);
    EXPECT_FALSE(psram.has_room(1));
    EXPECT_TRUE(psram.take(1) == Place::Nowhere);
    psram.give_back(100000, Place::LargePiece);
    EXPECT_EQ(psram.largest(), 100000u);
}

TEST(sim_psram_refuses_a_large_block_though_enough_is_free_in_small_pieces)
{
    SimPsram psram(1000000, 65535);
    EXPECT_EQ(psram.free(), 1000000u);
    EXPECT_EQ(psram.largest(), 65535u);
    EXPECT_FALSE(psram.has_room(65536));
    EXPECT_TRUE(psram.take(65536) == Place::Nowhere);
    EXPECT_TRUE(psram.take(65535) == Place::LargePiece);
}

TEST(sim_psram_small_blocks_leave_the_large_piece_alone)
{
    SimPsram psram(3 * SMALL + 65536, 65536);
    EXPECT_TRUE(psram.take(1) == Place::SmallPieces);
    EXPECT_TRUE(psram.take(SMALL) == Place::SmallPieces);
    EXPECT_EQ(psram.largest(), 65536u);
    EXPECT_TRUE(psram.take(SMALL + 1) == Place::LargePiece);
    EXPECT_EQ(psram.largest(), 65536u - SMALL - 1);
    psram.give_back(SMALL + 1, Place::LargePiece);
    psram.give_back(SMALL, Place::SmallPieces);
    psram.give_back(1, Place::SmallPieces);
    EXPECT_EQ(psram.largest(), 65536u);
    EXPECT_EQ(psram.free(), 3u * SMALL + 65536);
}

TEST(sim_psram_a_small_block_comes_back_as_a_small_piece_while_the_large_one_is_in_use)
{
    SimPsram psram(2 * SMALL, SMALL);
    EXPECT_TRUE(psram.take(SMALL) == Place::SmallPieces);
    EXPECT_TRUE(psram.take(SMALL) == Place::LargePiece);
    psram.give_back(SMALL, Place::SmallPieces);
    psram.give_back(SMALL, Place::LargePiece);
    EXPECT_TRUE(psram.take(SMALL) == Place::SmallPieces);
    EXPECT_TRUE(psram.take(SMALL) == Place::LargePiece);
    psram.give_back(1000, Place::SmallPieces);
    EXPECT_TRUE(psram.take(1000) == Place::SmallPieces);
}

TEST(sim_psram_small_blocks_go_into_the_large_piece_when_the_small_ones_are_full)
{
    SimPsram psram(1000 + 100, 1000);
    EXPECT_TRUE(psram.take(101) == Place::LargePiece);
    EXPECT_TRUE(psram.take(100) == Place::SmallPieces);
    EXPECT_TRUE(psram.take(1) == Place::LargePiece);
    EXPECT_EQ(psram.free(), 898u);
}

TEST(sim_psram_only_small_pieces_have_room_for_small_blocks)
{
    SimPsram psram(10 * SMALL, 0);
    EXPECT_EQ(psram.largest(), SMALL);
    EXPECT_TRUE(psram.has_room(SMALL));
    EXPECT_FALSE(psram.has_room(SMALL + 1));
    psram.set(100, 0);
    EXPECT_EQ(psram.largest(), 100u);
    EXPECT_FALSE(psram.has_room(101));
}

TEST(sim_psram_what_was_taken_before_a_test_set_it_comes_back_as_small_pieces)
{
    SimPsram psram(100000, 100000);
    const Place place = psram.take(60000);
    psram.set(8000, 5000);
    EXPECT_EQ(psram.free(), 8000u);
    EXPECT_EQ(psram.largest(), 5000u);
    psram.give_back(60000, place);
    EXPECT_EQ(psram.free(), 68000u);
    EXPECT_EQ(psram.largest(), 5000u);
    EXPECT_FALSE(psram.has_room(5001));
}

TEST(sim_psram_what_was_taken_before_fills_the_large_piece_up_only)
{
    SimPsram psram(100000, 100000);
    const Place before = psram.take(60000);
    psram.set(50000, 50000);
    const Place after = psram.take(20000);
    psram.give_back(60000, before);
    EXPECT_EQ(psram.largest(), 50000u);
    psram.give_back(20000, after);
    EXPECT_EQ(psram.largest(), 50000u);
    EXPECT_EQ(psram.free(), 110000u);
}

TEST(sim_psram_no_more_is_in_one_piece_than_is_free)
{
    SimPsram psram(1000, 2000);
    EXPECT_EQ(psram.free(), 1000u);
    EXPECT_EQ(psram.largest(), 1000u);
    const Place place = psram.take(900);
    psram.give_back(900, place);
    EXPECT_EQ(psram.largest(), 1000u);
    psram.set(0, 1);
    EXPECT_EQ(psram.free(), 0u);
}

TEST(sim_psram_takes_the_largest_figures)
{
    SimPsram psram(UINT32_MAX, UINT32_MAX);
    EXPECT_TRUE(psram.take(SIZE_MAX) == Place::Nowhere);
    EXPECT_TRUE(psram.take((size_t)UINT32_MAX + 1) == Place::Nowhere);
    EXPECT_TRUE(psram.take(UINT32_MAX) == Place::LargePiece);
    EXPECT_EQ(psram.free(), 0u);
}

TEST(sim_psram_stays_full_when_what_was_taken_before_comes_back)
{
    SimPsram psram(100000, 100000);
    const Place before = psram.take(60000);
    psram.set(UINT32_MAX, 0);
    psram.give_back(60000, before);
    EXPECT_EQ(psram.free(), UINT32_MAX);
    EXPECT_EQ(psram.largest(), SMALL);
}

TEST(sim_psram_nothing_comes_back_from_a_refused_block)
{
    SimPsram psram(1000, 1000);
    psram.give_back(5000, Place::Nowhere);
    EXPECT_EQ(psram.free(), 1000u);
}

/* There is room for two blocks at a time, and each thread wants one all the time. */
TEST(sim_psram_three_threads_never_take_more_than_there_is)
{
    static constexpr int ROUNDS = 50000;
    SimPsram psram(2500, 2500);
    std::atomic<int> running{0}, holding{0}, too_many{0};
    const auto take_and_give_back = [&] {
        running++;
        while (running < 3) {}
        for (int i = 0; i < ROUNDS; i++) {
            const Place place = psram.take(1000);
            if (place == Place::Nowhere) continue;
            if (++holding > 2) too_many++;
            holding--;
            psram.give_back(1000, place);
        }
    };
    std::thread second(take_and_give_back), third(take_and_give_back);
    take_and_give_back();
    second.join();
    third.join();
    EXPECT_EQ(too_many, 0);
    EXPECT_EQ(psram.free(), 2500u);
    EXPECT_EQ(psram.largest(), 2500u);
}

#endif /* LIFECYCLE_HOST_TEST */
