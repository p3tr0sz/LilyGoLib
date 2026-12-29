#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  card_taken_out_test.cpp
 * @brief Host tests for a slot that looks empty: the card is out, or the pin could not be read.
 */
#include "tools/host_test.h"

#include "fake_card_slot.h"
#include "services/storage/shared_card.h"

namespace {

struct Watch {
    FakeSlot slot;
    SharedCard card{ slot, fake_card_clock };
};

void a_second_goes_by() { fake_card_ms() += 1000; }

}   // namespace

TEST(storage_unmounts_a_card_that_was_taken_out)
{
    Watch watch;
    mount_card(watch.card);
    watch.slot.is_in = false;
    watch.card.look();
    a_second_goes_by();
    const CardState now = watch.card.look();
    EXPECT_TRUE(now.slot == SlotState::Empty);
    EXPECT_FALSE(now.is_mounted);
    EXPECT_FALSE(watch.card.may_be_gone());
    EXPECT_EQ(now.bytes, 0u);
    EXPECT_EQ(watch.slot.unmounts, 1);
    watch.card.look();
    EXPECT_EQ(watch.slot.unmounts, 1);              /* once */
}

TEST(storage_does_not_unmount_a_card_when_the_pin_could_not_be_read_once)
{
    Watch watch;
    mount_card(watch.card);
    for (int times = 0; times < 3; times++) {
        watch.slot.failed_reads = 1;
        const CardState now = watch.card.look();
        EXPECT_TRUE(now.slot == SlotState::HasCard);
        EXPECT_TRUE(now.is_mounted);
        EXPECT_TRUE(now.bytes > 0);
        EXPECT_TRUE(watch.card.may_be_gone());
        a_second_goes_by();
        EXPECT_TRUE(watch.card.look().is_mounted);  /* a good one: the next that fails is the first again */
        EXPECT_FALSE(watch.card.may_be_gone());
        a_second_goes_by();
    }
    EXPECT_EQ(watch.slot.unmounts, 0);
    watch.slot.failed_reads = 2;
    EXPECT_TRUE(watch.card.look().is_mounted);
    a_second_goes_by();
    EXPECT_FALSE(watch.card.look().is_mounted);
    EXPECT_EQ(watch.slot.unmounts, 1);
}

/* The web server, a page and a speed test look one right after the other, and the bus is out of order for all of them. */
TEST(storage_does_not_believe_two_reads_of_the_pin_that_one_fault_can_have_spoiled)
{
    for (const uint32_t fault_ms : { 1, 100, 200, 400 }) {
        for (const uint32_t between_ms : { 1, 24, 100, 300 }) {
            Watch watch;
            mount_card(watch.card);
            const uint32_t from_ms = fake_card_ms();
            watch.slot.break_bus_for(fault_ms);
            while (fake_card_ms() - from_ms < 2000) {
                EXPECT_TRUE(watch.card.look().is_mounted);
                fake_card_ms() += between_ms;
            }
            EXPECT_EQ(watch.slot.unmounts, 0);
        }
    }
}

/* One look on each side of the half second: it counts from the end of the first read to the start of the second. */
TEST(storage_waits_from_the_end_of_one_read_to_the_start_of_the_next)
{
    Watch watch;
    mount_card(watch.card);
    watch.slot.break_bus_for(10000);
    EXPECT_TRUE(watch.card.look().is_mounted);
    fake_card_ms() += 499;
    EXPECT_TRUE(watch.card.look().is_mounted);      /* took 100 ms, but began too early */
    EXPECT_FALSE(watch.card.look().is_mounted);
}

TEST(storage_begins_again_with_a_doubt_that_nobody_followed_up)
{
    Watch watch;
    mount_card(watch.card);
    for (const uint32_t later_ms : { 5001, 60000, 3600000 }) {
        watch.slot.failed_reads = 1;
        EXPECT_TRUE(watch.card.look().is_mounted);
        fake_card_ms() += later_ms;
        watch.slot.failed_reads = 1;                /* the page was closed meanwhile, and the web server was off */
        EXPECT_TRUE(watch.card.look().is_mounted);
        EXPECT_TRUE(watch.card.look().is_mounted);
    }
    EXPECT_EQ(watch.slot.unmounts, 0);
    watch.slot.is_in = false;
    EXPECT_TRUE(watch.card.look().is_mounted);
    fake_card_ms() += 5000;
    EXPECT_FALSE(watch.card.look().is_mounted);
}

/* Files or a page asks once and never again, and the web server is off. The loop comes round every 5 ms. */
TEST(storage_follows_up_a_doubt_that_nobody_comes_back_for)
{
    for (const uint32_t asked_again_ms : { 5001, 60000 }) {
        Watch watch;
        mount_card(watch.card);
        watch.slot.is_in = false;
        EXPECT_TRUE(watch.card.look().is_mounted);
        const int reads = watch.slot.reads_of_pin;
        const uint32_t from_ms = fake_card_ms();
        for (; watch.slot.unmounts == 0 && fake_card_ms() - from_ms < asked_again_ms; fake_card_ms() += 5) watch.card.poll();
        EXPECT_EQ(watch.slot.unmounts, 1);
        EXPECT_EQ(watch.slot.reads_of_pin, reads + 1);      /* not in every round: with a broken bus each one takes 0.1 s */
        EXPECT_TRUE(fake_card_ms() - from_ms >= 500 && fake_card_ms() - from_ms <= 510);
        EXPECT_FALSE(watch.card.may_be_gone());
    }
}

TEST(storage_follows_up_a_doubt_that_slept_with_the_watch)
{
    Watch watch;
    mount_card(watch.card);
    watch.slot.is_in = false;
    watch.card.look();
    fake_card_ms() += 3600000;                      /* the loop stood still */
    watch.card.poll();
    EXPECT_EQ(watch.slot.unmounts, 0);
    fake_card_ms() += 500;
    watch.card.poll();
    EXPECT_EQ(watch.slot.unmounts, 1);
}

TEST(storage_unmounts_nothing_in_its_loop_because_of_one_fault)
{
    for (const uint32_t fault_ms : { 1, 100, 200, 400 }) {
        Watch watch;
        mount_card(watch.card);
        watch.slot.break_bus_for(fault_ms);
        EXPECT_TRUE(watch.card.look().is_mounted);
        for (int rounds = 0; rounds < 400; rounds++) {
            watch.card.poll();
            fake_card_ms() += 5;
        }
        EXPECT_EQ(watch.slot.unmounts, 0);
        EXPECT_FALSE(watch.card.may_be_gone());
        EXPECT_TRUE(watch.card.look().is_mounted);
    }
}

TEST(storage_asks_nothing_in_its_loop_while_there_is_no_doubt)
{
    Watch watch;
    mount_card(watch.card);
    watch.card.look();
    const int reads = watch.slot.reads_of_pin;
    watch.slot.is_in = false;                       /* nobody looks, so nobody knows */
    for (int rounds = 0; rounds < 1000; rounds++) {
        watch.card.poll();
        fake_card_ms() += 5;
    }
    EXPECT_EQ(watch.slot.reads_of_pin, reads);
    EXPECT_EQ(watch.slot.unmounts, 0);
}

TEST(storage_notices_within_a_second_that_a_card_was_taken_out_when_it_is_looked_at_twice_a_second)
{
    for (uint32_t since_look_ms = 0; since_look_ms < 500; since_look_ms += 50) {
        Watch watch;
        mount_card(watch.card);
        watch.card.look();
        fake_card_ms() += since_look_ms;
        watch.slot.is_in = false;
        const uint32_t out_ms = fake_card_ms();
        fake_card_ms() += 500 - since_look_ms;
        EXPECT_TRUE(watch.card.look().is_mounted);
        fake_card_ms() += 500;
        EXPECT_FALSE(watch.card.look().is_mounted);
        EXPECT_TRUE(fake_card_ms() - out_ms <= 1000);
    }
}

TEST(storage_asks_nothing_of_a_card_that_may_be_gone)
{
    Watch watch;
    mount_card(watch.card);
    watch.slot.is_in = false;
    EXPECT_FALSE(watch.card.space().has_value());
    EXPECT_FALSE(watch.card.space_if_known().has_value());
    EXPECT_FALSE(watch.card.bus_speed_hz().has_value());
    EXPECT_EQ(watch.slot.counts, 0);
    EXPECT_EQ(watch.slot.sectors_read, 0);
    EXPECT_TRUE(watch.card.keep_mounted().is_mounted);
    watch.card.unmount();                           /* a person does not wait for the second look */
    EXPECT_FALSE(watch.card.look().is_mounted);
    EXPECT_FALSE(watch.card.may_be_gone());
}

/* There is nothing to lose. */
TEST(storage_believes_at_once_that_a_slot_without_a_mounted_card_is_empty)
{
    Watch watch;
    watch.slot.is_in = false;
    EXPECT_TRUE(watch.card.look().slot == SlotState::Empty);
    EXPECT_FALSE(watch.card.may_be_gone());
}

/* The loop may be the first to know. The test hears of it with its next step. */
TEST(storage_ends_a_speed_test_whose_card_its_loop_found_gone)
{
    Watch watch;
    mount_card(watch.card);
    watch.slot.file.write_ms = 10;
    uint8_t block[SpeedTest::BLOCK_BYTES] = {};
    SpeedTest test(watch.card, fake_card_clock, block);
    test.step();
    test.step();
    watch.slot.is_in = false;
    EXPECT_TRUE(test.step() == SpeedTestState::Writing);
    fake_card_ms() += 500;
    watch.card.poll();
    EXPECT_EQ(watch.slot.unmounts, 1);
    EXPECT_EQ(watch.slot.file.forgotten, 1u);
    EXPECT_TRUE(test.step() == SpeedTestState::WriteFailed);
    EXPECT_EQ(watch.slot.file.removes, 0u);
}
#endif /* LIFECYCLE_HOST_TEST */
