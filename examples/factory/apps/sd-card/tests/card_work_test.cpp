#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  card_work_test.cpp
 * @brief Host tests for what is known of the card, for mounting it step by step, and for what goes with either and a speed test.
 */
#include "tools/host_test.h"

#include "on_card.h"

using namespace sd_card;

TEST(sd_card_that_is_not_mounted_has_no_details)
{
    OnCard on;
    EXPECT_TRUE(on->card().slot == SlotState::HasCard);
    EXPECT_FALSE(on->card().is_mounted);
    EXPECT_FALSE(on->has_next_step());
    EXPECT_FALSE(on->details().bus_speed_hz.has_value());
    EXPECT_FALSE(on->details().free_bytes.has_value());
    EXPECT_EQ(on.card.reads_of_details, 0);
}

TEST(sd_card_details_are_read_in_a_step_of_their_own)
{
    OnCard on(a_mounted_card());
    EXPECT_TRUE(on->card().is_mounted);
    EXPECT_EQ(on.card.reads_of_details, 0);                 /* so that the page is seen before */
    EXPECT_TRUE(on->has_next_step());
    on->step();
    EXPECT_EQ(*on->details().bus_speed_hz, 4000000u);
    EXPECT_EQ(*on->details().free_bytes, on.card.free_bytes);
    EXPECT_FALSE(on->has_next_step());
    on->look();
    EXPECT_FALSE(on->has_next_step());                      /* once is enough */
    on.card.free_bytes = 5;
    on->read_details_again();
    on->step();
    EXPECT_EQ(*on->details().free_bytes, 5u);
}

TEST(sd_card_details_that_are_not_known_are_not_made_up)
{
    FakeCard card = a_mounted_card();
    card.tells_speed = card.knows_space = false;
    OnCard on(card);
    on->step();
    EXPECT_FALSE(on->details().bus_speed_hz.has_value());
    EXPECT_FALSE(on->details().free_bytes.has_value());
    EXPECT_EQ(on.card.counts, 0);                           /* that can take 10 s */
}

TEST(sd_card_that_may_be_gone_is_looked_at_again_soon_and_asked_for_nothing)
{
    OnCard on(a_mounted_card());
    on.card.doubts = 2;
    for (int i = 0; i < 2; i++) {
        EXPECT_TRUE(on->has_next_step());
        on->step();
        EXPECT_EQ(on.card.reads_of_details, 0);
    }
    on->step();
    EXPECT_EQ(on.card.reads_of_details, 1);
    EXPECT_FALSE(on->has_next_step());
    on.card.doubts = 1;
    EXPECT_TRUE(on->has_next_step());
    on.card.is_in = false;
    on->step();
    EXPECT_TRUE(on->card().slot == SlotState::Empty);
    EXPECT_FALSE(on->has_next_step());
}

TEST(sd_card_is_mounted_and_then_known)
{
    OnCard on;
    on->start_mount();
    EXPECT_TRUE(on->is_mounting());
    EXPECT_TRUE(on.card.tries.empty());                     /* so that the page is seen before */
    EXPECT_EQ(on->progress().percent, 0);
    EXPECT_EQ(on->progress().next_speed_hz, 4000000u);
    on->step();
    EXPECT_FALSE(on->is_mounting());
    EXPECT_TRUE(on->card().is_mounted);
    EXPECT_FALSE(on->details().bus_speed_hz.has_value());
    on->step();
    EXPECT_EQ(*on->details().bus_speed_hz, 4000000u);
}

TEST(sd_card_that_does_not_answer_is_tried_at_every_speed)
{
    OnCard on(a_dead_card());
    on->start_mount();
    int percent = -1;
    size_t steps = 0;
    while (on->is_mounting()) {
        EXPECT_TRUE(on->progress().percent > percent && on->progress().percent < 100);
        percent = on->progress().percent;
        const uint32_t next_hz = on->progress().next_speed_hz;
        on->step();
        EXPECT_EQ(on.card.tries.size(), ++steps);
        EXPECT_EQ(on.card.tries.back(), next_hz);
    }
    EXPECT_TRUE(steps > 1);
    EXPECT_TRUE(on->has_failed());
    EXPECT_FALSE(on->has_next_step());
    EXPECT_EQ(on.card.mounts_under_way, 0);
}

TEST(sd_card_mount_can_be_stopped)
{
    OnCard on(a_dead_card());
    on->start_mount();
    on->step();
    on->stop();
    EXPECT_FALSE(on->is_mounting());
    EXPECT_FALSE(on->has_next_step());
    EXPECT_FALSE(on->has_failed());
    EXPECT_EQ(on.card.tries.size(), 1u);
    EXPECT_EQ(on.card.mounts_under_way, 0);                 /* the web server may mount again */
}

/* A failure that a person sees right after a tap on "Stop" would look like a new one. */
TEST(sd_card_mount_that_was_stopped_has_not_failed_though_an_earlier_one_has)
{
    OnCard on(a_dead_card());
    on->start_mount();
    on.step_to_the_end();
    EXPECT_TRUE(on->has_failed());
    on->start_mount();
    on->step();
    on->stop();
    EXPECT_FALSE(on->has_failed());
    on->look();
    EXPECT_FALSE(on->has_failed());
    on->start_mount();
    on.step_to_the_end();
    EXPECT_TRUE(on->has_failed());

    on->start_mount();
    on->stop();
    on.card.has_failed = false;                             /* another card */
    on->look();
    on.card.has_failed = true;                              /* that the web server could not mount */
    on->look();
    EXPECT_TRUE(on->has_failed());
}

TEST(sd_card_mount_ends_at_once_when_there_is_nothing_to_do)
{
    OnCard empty;
    empty.card.is_in = false;                               /* taken out since the last look */
    empty->start_mount();
    EXPECT_FALSE(empty->is_mounting());
    EXPECT_TRUE(empty->card().slot == SlotState::Empty);

    OnCard by_somebody_else;
    by_somebody_else.card.mounted_hz = 4000000;
    by_somebody_else->start_mount();
    EXPECT_FALSE(by_somebody_else->is_mounting());
    EXPECT_TRUE(by_somebody_else->card().is_mounted);
    EXPECT_TRUE(by_somebody_else.card.tries.empty());
}

TEST(sd_card_that_is_taken_out_ends_its_mount)
{
    OnCard on(a_dead_card());
    on->start_mount();
    on->step();
    on.card.is_in = false;
    on->look();
    on->step();
    EXPECT_FALSE(on->is_mounting());
    EXPECT_TRUE(on->card().slot == SlotState::Empty);
    EXPECT_FALSE(on->has_failed());
    EXPECT_EQ(on.card.mounts_under_way, 0);
}

TEST(sd_card_does_one_thing_at_a_time)
{
    OnCard mounting(a_dead_card());
    mounting->start_test();                                 /* nothing is mounted */
    EXPECT_FALSE(mounting->is_testing());
    mounting->start_mount();
    mounting->step();
    mounting->start_mount();                                /* it does not begin again */
    EXPECT_TRUE(mounting->progress().percent > 0);
    mounting.card.mounted_hz = 4000000;                     /* by somebody else */
    mounting->look();
    mounting->start_test();
    EXPECT_FALSE(mounting->is_testing());

    OnCard testing(a_mounted_card());
    testing->start_test();
    testing->step();
    testing->step();
    testing->start_test();
    EXPECT_TRUE(testing->progress().percent > 0);
    testing.card.mounted_hz = 0;                            /* by somebody else, and not seen yet */
    testing->start_mount();
    EXPECT_FALSE(testing->is_mounting());
}

TEST(sd_card_keeps_the_display_on_only_while_a_person_waits)
{
    OnCard on;
    EXPECT_TRUE(display_may_go_dark());
    on->start_mount();
    EXPECT_FALSE(display_may_go_dark());
    on->step();
    EXPECT_TRUE(display_may_go_dark());
    on->start_test();
    EXPECT_FALSE(display_may_go_dark());
    on.step_until_it_reads();
    EXPECT_FALSE(display_may_go_dark());
    on.step_to_the_end();
    EXPECT_TRUE(display_may_go_dark());
    on->start_test();
    on->stop();
    EXPECT_TRUE(display_may_go_dark());
    on->start_test();
    on.card.is_in = false;
    on->look();
    EXPECT_TRUE(display_may_go_dark());
}

TEST(sd_card_that_is_left_in_the_middle_is_as_before)
{
    OnCard mounting(a_dead_card());
    mounting->start_mount();
    mounting->step();
    mounting.work.reset();
    EXPECT_EQ(mounting.card.mounts_under_way, 0);
    EXPECT_FALSE(mounting.card.has_failed);

    OnCard testing(a_mounted_card());
    testing->start_test();
    testing->step();
    EXPECT_TRUE(testing.card.file.is_on_card);
    testing.work.reset();
    EXPECT_FALSE(testing.card.file.is_on_card);
    EXPECT_TRUE(display_may_go_dark());
}

TEST(sd_card_on_a_board_that_cannot_see_the_slot_can_be_mounted)
{
    FakeCard card;
    card.is_in = false;
    card.when_empty = SlotState::Unknown;
    OnCard on(card);
    EXPECT_TRUE(on->card().slot == SlotState::Unknown);
    on->start_mount();
    EXPECT_TRUE(on->is_mounting());
    on.step_to_the_end();
    EXPECT_TRUE(on->card().slot == SlotState::Unknown);
    EXPECT_EQ(on.card.mounts_under_way, 0);
}

TEST(sd_card_does_not_open_without_its_memory)
{
    const FakeAppMemory nothing(nullptr, 0);
    FakeCard card;
    bool has_thrown = false;
    try {
        CardWork work(card, fake_clock, nothing);
    } catch (const std::bad_alloc &) {
        has_thrown = true;
    }
    EXPECT_TRUE(has_thrown);
}
#endif
