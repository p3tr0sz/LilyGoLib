#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  shared_card_threads_test.cpp
 * @brief The loop follows up a doubt while other tasks have the bus or the card; also under the thread sanitizer.
 */
#include "tools/host_test.h"

#include "fake_card_slot.h"
#include "services/storage/shared_card.h"

#include <atomic>
#include <chrono>
#include <thread>

namespace {

/* Mounted, taken out, and looked at once, half a second ago. */
struct WatchInDoubt {
    WatchInDoubt()
    {
        mount_card(card);
        slot.is_in = false;
        card.look();
        fake_card_ms() += 500;
    }

    FakeSlot slot;
    SharedCard card{ slot, fake_card_clock };
};

}   // namespace

/* The radio has the bus until the loop has come round often enough: if poll() waited for it, this would not end by itself. */
TEST(storage_does_not_wait_in_its_loop_for_a_bus_that_another_task_has)
{
    constexpr int ROUNDS = 1000;
    WatchInDoubt watch;
    std::atomic<bool> has_bus{ false };
    std::atomic<int> rounds{ 0 };
    int rounds_when_given_up = 0;
    std::thread radio([&] {
        const std::lock_guard<std::mutex> bus(watch.slot.bus);
        has_bus = true;
        for (int waited_ms = 0; rounds < ROUNDS && waited_ms < 5000; waited_ms++) {
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
        rounds_when_given_up = rounds;
    });
    while (!has_bus) std::this_thread::yield();
    for (; rounds < ROUNDS - 1; rounds++) watch.card.poll();
    EXPECT_TRUE(watch.card.may_be_gone());          /* the doubt stays */
    EXPECT_EQ(watch.slot.unmounts, 0);
    rounds++;
    radio.join();
    EXPECT_EQ(rounds_when_given_up, ROUNDS);
    watch.card.poll();
    EXPECT_FALSE(watch.card.may_be_gone());
    EXPECT_EQ(watch.slot.unmounts, 1);
}

/* As the loop and a request of the web server: whoever uses the card has the board lock for that, and the bus as well. */
TEST(storage_unmounts_in_its_loop_only_between_the_accesses_of_other_tasks)
{
    for (int times = 0; times < 50; times++) {
        WatchInDoubt watch;
        std::mutex board;
        std::atomic<bool> is_over{ false };
        int lost_in_the_middle = 0;
        std::thread request([&] {
            while (!is_over) {
                const std::lock_guard<std::mutex> lock(board);
                const std::lock_guard<std::mutex> bus(watch.slot.bus);
                const uint32_t mounted_hz = watch.slot.mounted_hz;
                std::this_thread::yield();
                if (watch.slot.mounted_hz != mounted_hz) lost_in_the_middle++;
            }
        });
        for (int rounds = 0; rounds < 200 || watch.slot.unmounts == 0; rounds++) {
            const std::lock_guard<std::mutex> lock(board);
            watch.card.poll();
            fake_card_ms() += 5;
        }
        is_over = true;
        request.join();
        EXPECT_EQ(watch.slot.unmounts, 1);
        EXPECT_FALSE(watch.card.may_be_gone());
        EXPECT_EQ(lost_in_the_middle, 0);
    }
}

/* The player has no board lock, so it can begin a read when the loop has just seen that the bus is free. */
TEST(storage_tries_again_when_the_player_took_the_bus_right_before_the_unmount)
{
    WatchInDoubt watch;
    std::atomic<bool> is_reading{ false }, may_end{ false };
    std::thread player;
    watch.slot.before_an_unmount = [&] {
        if (player.joinable()) return;
        player = std::thread([&] {
            const std::lock_guard<std::mutex> read(watch.slot.bus);
            is_reading = true;
            while (!may_end) std::this_thread::yield();
        });
        while (!is_reading) std::this_thread::yield();
    };
    watch.card.poll();
    EXPECT_EQ(watch.slot.refused_unmounts, 1);
    EXPECT_TRUE(watch.card.may_be_gone());
    EXPECT_TRUE(watch.card.look().is_mounted);
    may_end = true;
    if (player.joinable()) player.join();
    watch.slot.before_an_unmount = nullptr;
    watch.card.poll();
    EXPECT_EQ(watch.slot.unmounts, 1);
    EXPECT_FALSE(watch.card.may_be_gone());
}
#endif /* LIFECYCLE_HOST_TEST */
