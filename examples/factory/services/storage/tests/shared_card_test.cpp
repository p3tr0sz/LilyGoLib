#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  shared_card_test.cpp
 * @brief Host tests for what is said of the card, and for when it is mounted without a person.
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

TEST(storage_says_kind_and_size_only_of_a_mounted_card)
{
    Watch watch;
    CardState now = watch.card.look();
    EXPECT_TRUE(now.slot == SlotState::HasCard);
    EXPECT_FALSE(now.is_mounted);
    EXPECT_FALSE(now.has_failed);
    EXPECT_TRUE(now.kind == CardKind::Unknown);
    EXPECT_EQ(now.bytes, 0u);
    EXPECT_FALSE(watch.card.space().has_value());
    EXPECT_FALSE(watch.card.bus_speed_hz().has_value());
    EXPECT_EQ(watch.slot.sectors_read, 0);

    EXPECT_TRUE(mount_card(watch.card));
    now = watch.card.look();
    EXPECT_TRUE(now.is_mounted);
    EXPECT_TRUE(now.kind == CardKind::Sdhc);
    EXPECT_EQ(now.bytes, 32000000000u);
    EXPECT_EQ(watch.card.space()->free, 8000000000u);
}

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

TEST(storage_on_a_board_that_cannot_see_the_slot_goes_by_what_is_mounted)
{
    Watch watch;
    watch.slot.can_see = false;
    EXPECT_TRUE(watch.card.look().slot == SlotState::Unknown);
    mount_card(watch.card);
    EXPECT_TRUE(watch.card.look().slot == SlotState::HasCard);
    watch.card.unmount();
    EXPECT_TRUE(watch.card.look().slot == SlotState::Unknown);
    EXPECT_FALSE(watch.slot.asked_blindly);
}

TEST(storage_tells_the_real_speed_whoever_mounted_the_card)
{
    Watch watch;
    watch.slot.mounted_hz = 40000000;               /* the board library, past the service */
    EXPECT_EQ(*watch.card.bus_speed_hz(), 20000000u);
    watch.slot.mounted_hz = 4000000;
    EXPECT_EQ(*watch.card.bus_speed_hz(), 4000000u);
}

TEST(storage_does_not_read_a_sector_during_a_speed_test)
{
    Watch watch;
    mount_card(watch.card);
    watch.slot.file.is_there_now = true;
    EXPECT_FALSE(watch.card.bus_speed_hz().has_value());
    EXPECT_EQ(watch.slot.sectors_read, 0);
    watch.slot.file.is_there_now = false;
    EXPECT_TRUE(watch.card.bus_speed_hz().has_value());
}

TEST(storage_tells_the_free_space_without_counting_if_it_is_known)
{
    Watch watch;
    EXPECT_FALSE(watch.card.space_if_known().has_value());
    EXPECT_EQ(watch.slot.sectors_read, 0);
    mount_card(watch.card);
    EXPECT_EQ(watch.card.space_if_known()->free, 8000000000u);
    watch.slot.file.is_there_now = true;
    EXPECT_FALSE(watch.card.space_if_known().has_value());
    EXPECT_EQ(watch.slot.sectors_read, 1);
    watch.slot.file.is_there_now = false;
    watch.slot.has_free_count = false;
    EXPECT_FALSE(watch.card.space_if_known().has_value());
    EXPECT_EQ(watch.slot.counts, 0);
}

TEST(storage_removes_the_file_of_a_speed_test_before_it_unmounts)
{
    Watch by_person;
    mount_card(by_person.card);
    by_person.slot.file.is_there_now = true;
    by_person.card.unmount();
    EXPECT_EQ(by_person.slot.file.removes, 1u);
    EXPECT_FALSE(by_person.slot.file_was_there);

    Watch taken_out;
    mount_card(taken_out.card);
    taken_out.slot.file.is_there_now = true;
    taken_out.slot.is_in = false;
    taken_out.card.look();
    a_second_goes_by();
    taken_out.card.look();
    EXPECT_FALSE(taken_out.slot.file.is_there_now);
    EXPECT_EQ(taken_out.slot.file.removes, 0u);     /* that card does not answer any more */
}

TEST(storage_keeps_a_card_mounted_that_was_put_in)
{
    Watch watch;
    watch.slot.is_in = false;
    watch.card.keep_mounted();
    EXPECT_TRUE(watch.slot.tries.empty());
    watch.slot.is_in = true;
    EXPECT_TRUE(watch.card.keep_mounted().is_mounted);
    EXPECT_TRUE(watch.card.keep_mounted().is_mounted);
    EXPECT_EQ(watch.slot.tries.size(), 1u);
}

TEST(storage_leaves_a_card_alone_that_a_person_unmounted_until_it_was_taken_out)
{
    Watch watch;
    mount_card(watch.card);
    watch.card.unmount();
    watch.slot.tries.clear();
    for (int second = 0; second < 5; second++) watch.card.keep_mounted();
    EXPECT_TRUE(watch.slot.tries.empty());
    EXPECT_FALSE(watch.card.look().has_failed);     /* a person did that, it did not fail */

    watch.slot.is_in = false;
    watch.card.keep_mounted();
    watch.slot.is_in = true;
    watch.card.keep_mounted();
    EXPECT_TRUE(watch.slot.is_mounted());
}

TEST(storage_mounts_a_card_again_that_a_person_unmounted_and_mounted_since)
{
    Watch watch;
    mount_card(watch.card);
    watch.card.unmount();
    EXPECT_TRUE(mount_card(watch.card));
    watch.slot.mounted_hz = 0;                      /* lost in a light sleep */
    watch.card.keep_mounted();
    EXPECT_TRUE(watch.slot.is_mounted());
}

TEST(storage_tries_a_card_that_failed_only_when_a_person_asks_or_it_was_taken_out)
{
    Watch watch;
    watch.slot.works_up_to_hz = 0;
    EXPECT_TRUE(watch.card.keep_mounted().has_failed);
    const size_t all = watch.slot.tries.size();
    watch.card.keep_mounted();
    EXPECT_EQ(watch.slot.tries.size(), all);

    watch.card.unmount();                           /* there was nothing to unmount */
    EXPECT_TRUE(watch.card.look().has_failed);

    {
        CardMount again(watch.card);
        again.step();
        EXPECT_TRUE(watch.card.look().has_failed);  /* until it is mounted */
    }

    watch.slot.is_in = false;
    EXPECT_FALSE(watch.card.look().has_failed);
    watch.slot.is_in = true;
    watch.slot.works_up_to_hz = UINT32_MAX;
    watch.card.keep_mounted();
    EXPECT_TRUE(watch.slot.is_mounted());
    EXPECT_FALSE(watch.card.look().has_failed);
}

TEST(storage_forgets_a_failure_when_somebody_else_mounted_the_card)
{
    Watch watch;
    watch.slot.works_up_to_hz = 0;
    watch.card.keep_mounted();
    watch.slot.mounted_hz = 4000000;                /* the board library after a light sleep */
    EXPECT_FALSE(watch.card.look().has_failed);
    watch.card.unmount();
    EXPECT_FALSE(watch.card.look().has_failed);
}

TEST(storage_does_not_keep_trying_where_it_cannot_see_the_slot)
{
    Watch watch;
    watch.slot.can_see = false;
    for (int second = 0; second < 5; second++) watch.card.keep_mounted();
    EXPECT_TRUE(watch.slot.tries.empty());
}

TEST(storage_does_not_mount_a_mounted_card_at_another_speed)
{
    Watch watch;
    mount_card(watch.card);
    watch.card.mount_at(1000000);
    EXPECT_EQ(watch.slot.tries, Speeds{ 4000000 });
}
#endif
