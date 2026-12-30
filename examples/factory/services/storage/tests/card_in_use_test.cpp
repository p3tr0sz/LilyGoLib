#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  card_in_use_test.cpp
 * @brief Host tests for a card that cannot be unmounted now, as another task is inside a read of it.
 */
#include "tools/host_test.h"

#include "fake_card_slot.h"
#include "services/storage/shared_card.h"

namespace {

struct Watch {
    Watch() { mount_card(card); }

    void one_look_and_half_a_second()
    {
        slot.is_in = false;
        card.look();
        fake_card_ms() += 500;
    }

    FakeSlot slot;
    SharedCard card{ slot, fake_card_clock };
};

}   // namespace

TEST(storage_keeps_a_card_that_was_taken_out_mounted_and_in_doubt_while_it_is_in_use)
{
    Watch watch;
    watch.one_look_and_half_a_second();
    watch.slot.busy_unmounts = 1;
    const CardState now = watch.card.look();
    EXPECT_EQ(watch.slot.refused_unmounts, 1);
    EXPECT_TRUE(now.is_mounted);
    EXPECT_TRUE(now.slot == SlotState::HasCard);
    EXPECT_TRUE(watch.card.may_be_gone());          /* so nobody asks the card for anything */
    EXPECT_FALSE(watch.card.space().has_value());
}

TEST(storage_unmounts_a_card_that_was_in_use_in_the_next_round_of_its_loop)
{
    Watch watch;
    watch.one_look_and_half_a_second();
    watch.slot.busy_unmounts = 3;
    for (int round = 1; round <= 3; round++) {
        watch.card.poll();
        EXPECT_EQ(watch.slot.refused_unmounts, round);
        EXPECT_TRUE(watch.card.may_be_gone());
        fake_card_ms() += 5;
    }
    watch.card.poll();
    EXPECT_EQ(watch.slot.unmounts, 1);
    EXPECT_FALSE(watch.card.may_be_gone());
    EXPECT_FALSE(watch.card.look().is_mounted);
}

/* The rule of two looks begins again after 5 s, also for a card that was in use all the time. */
TEST(storage_looks_twice_again_at_a_card_that_was_in_use_for_longer_than_a_doubt_lasts)
{
    Watch watch;
    watch.one_look_and_half_a_second();
    watch.slot.busy_unmounts = 1;
    watch.card.poll();
    fake_card_ms() += 5000;
    watch.card.poll();
    EXPECT_EQ(watch.slot.refused_unmounts, 1);
    EXPECT_EQ(watch.slot.unmounts, 0);
    EXPECT_TRUE(watch.card.may_be_gone());
    fake_card_ms() += 500;
    watch.card.poll();
    EXPECT_EQ(watch.slot.unmounts, 1);
}

TEST(storage_forgets_the_doubt_about_a_card_in_use_that_is_seen_again)
{
    Watch watch;
    watch.one_look_and_half_a_second();
    watch.slot.busy_unmounts = 1;
    watch.card.poll();
    watch.slot.is_in = true;
    watch.card.poll();
    EXPECT_FALSE(watch.card.may_be_gone());
    EXPECT_TRUE(watch.card.look().is_mounted);
    EXPECT_EQ(watch.slot.unmounts, 0);
}

TEST(storage_tells_a_person_that_a_card_in_use_was_not_unmounted)
{
    Watch watch;
    watch.slot.busy_unmounts = 1;
    EXPECT_FALSE(watch.card.unmount());
    EXPECT_TRUE(watch.card.keep_mounted().is_mounted);
    EXPECT_TRUE(watch.card.unmount());
    EXPECT_FALSE(watch.card.keep_mounted().is_mounted);
}

/* A refused unmount is not one that a person did: what is put in next is mounted. */
TEST(storage_does_not_take_a_refused_unmount_for_the_wish_of_a_person)
{
    Watch watch;
    watch.slot.busy_unmounts = 1;
    EXPECT_FALSE(watch.card.unmount());
    watch.slot.mounted_hz = 0;                      /* light sleep unmounts past the service */
    EXPECT_TRUE(watch.card.keep_mounted().is_mounted);
}

TEST(storage_ends_a_speed_test_when_a_person_unmounts_a_card_in_use)
{
    Watch watch;
    uint8_t block[SpeedTest::BLOCK_BYTES] = {};
    watch.slot.file.write_ms = 10;
    SpeedTest test(watch.card, fake_card_clock, block);
    test.step();
    EXPECT_TRUE(test.step() == SpeedTestState::Writing);
    watch.slot.busy_unmounts = 1;
    EXPECT_FALSE(watch.card.unmount());
    EXPECT_FALSE(watch.slot.file.is_there());
    EXPECT_TRUE(test.step() == SpeedTestState::WriteFailed);
    EXPECT_EQ(watch.slot.file.removes, 1u);
}

/* A read of a bad card or a radio that joins its network has the bus for longer than anybody waits for it. */
TEST(storage_keeps_its_doubt_when_it_looks_while_the_bus_is_busy)
{
    Watch watch;
    watch.slot.is_in = false;
    watch.card.look();
    fake_card_ms() += 200;
    watch.slot.is_bus_busy = true;
    EXPECT_TRUE(watch.card.look().is_mounted);
    EXPECT_TRUE(watch.card.may_be_gone());
    watch.slot.is_bus_busy = false;
    for (int round = 0; round < 100; round++, fake_card_ms() += 5) watch.card.poll();
    EXPECT_EQ(watch.slot.unmounts, 1);
}

TEST(storage_does_not_mount_a_mounted_card_again_because_the_bus_is_busy)
{
    Watch watch;
    const size_t tries = watch.slot.tries.size();
    watch.slot.is_bus_busy = true;
    EXPECT_TRUE(watch.card.keep_mounted().is_mounted);
    EXPECT_TRUE(mount_card(watch.card));
    EXPECT_EQ(watch.slot.tries.size(), tries);
}

/* The slot may have been misread twice: then the test goes on, as its file was not given up. */
TEST(storage_keeps_the_file_of_a_speed_test_while_the_card_is_in_use)
{
    Watch watch;
    uint8_t block[SpeedTest::BLOCK_BYTES] = {};
    watch.slot.file.write_ms = 10;
    SpeedTest test(watch.card, fake_card_clock, block);
    test.step();
    watch.one_look_and_half_a_second();
    watch.slot.busy_unmounts = 1;
    EXPECT_TRUE(test.step() == SpeedTestState::Writing);
    EXPECT_EQ(watch.slot.refused_unmounts, 1);
    EXPECT_EQ(watch.slot.file.forgotten, 0u);
    watch.slot.is_in = true;
    EXPECT_TRUE(test.step() == SpeedTestState::Writing);
    EXPECT_TRUE(watch.slot.file.writes > 0);
}
#endif /* LIFECYCLE_HOST_TEST */
