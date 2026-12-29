#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  speed_of_card_test.cpp
 * @brief Host tests for a speed test from the page: what it says at its end, and whose results they are.
 */
#include "tools/host_test.h"

#include "on_card.h"

using namespace sd_card;

TEST(sd_card_test_measures_and_leaves_no_file)
{
    OnCard on(a_mounted_card());
    on->step();
    EXPECT_TRUE(is_status(on, TestStatus::NotRun));
    on->start_test();
    EXPECT_TRUE(is_status(on, TestStatus::Running));
    EXPECT_FALSE(on.card.file.is_on_card);                  /* so that the page is seen before */
    on.step_until_it_reads();
    EXPECT_TRUE(on->progress().percent >= 50 && on->progress().percent < 100);
    EXPECT_EQ(*on->test().written_per_second, 409600u);
    EXPECT_FALSE(on->test().read_per_second.has_value());
    EXPECT_FALSE(on->has_measured());                       /* not before the end */
    on.step_to_the_end();
    EXPECT_TRUE(is_status(on, TestStatus::Done));
    EXPECT_EQ(*on->test().written_per_second, 409600u);
    EXPECT_EQ(*on->test().read_per_second, 409600u);
    EXPECT_TRUE(on->has_measured());
    EXPECT_FALSE(on.card.file.is_on_card);
    EXPECT_EQ(on.card.reads_of_details, 2);                 /* the web may have written meanwhile */
}

TEST(sd_card_test_that_fails_says_how_and_shows_no_number_it_did_not_measure)
{
    struct Fault {
        TestStatus status;
        FileStep when_created, how_bad;
        int bad_write, bad_read;
        bool has_written;
    };
    const Fault FAULTS[] = {
        { TestStatus::NoFile, FileStep::Failed, FileStep::Failed, 0, 0, false },
        { TestStatus::CardFull, FileStep::Full, FileStep::Full, 0, 0, false },
        { TestStatus::CardFull, FileStep::Ok, FileStep::Full, 60, 0, false },
        { TestStatus::WriteFailed, FileStep::Ok, FileStep::Failed, 1, 0, false },
        { TestStatus::ReadFailed, FileStep::Ok, FileStep::Ok, 0, 60, true },
    };
    for (const Fault &fault : FAULTS) {
        OnCard on(a_mounted_card());
        on.card.file.when_created = fault.when_created;
        on.card.file.how_bad = fault.how_bad;
        on.card.file.bad_write = fault.bad_write;
        on.card.file.bad_read = fault.bad_read;
        on->start_test();
        on.step_to_the_end();
        EXPECT_TRUE(is_status(on, fault.status));
        EXPECT_EQ(on->test().written_per_second.has_value(), fault.has_written);
        EXPECT_FALSE(on->test().read_per_second.has_value());
        EXPECT_EQ(on->has_measured(), fault.has_written);
        EXPECT_FALSE(on.card.file.is_on_card);
        EXPECT_FALSE(on->is_testing());
    }
}

TEST(sd_card_test_that_took_no_time_has_measured_nothing)
{
    OnCard on(a_mounted_card());
    on.card.file.block_ms = 0;
    on->start_test();
    on.step_to_the_end();
    EXPECT_TRUE(is_status(on, TestStatus::Done));
    EXPECT_FALSE(on->test().written_per_second.has_value());
    EXPECT_FALSE(on->has_measured());
}

TEST(sd_card_test_can_be_stopped_and_keeps_what_it_measured)
{
    OnCard on(a_mounted_card());
    on->start_test();
    on->step();
    on->step();
    EXPECT_TRUE(on.card.file.is_on_card);
    on->stop_test();
    EXPECT_TRUE(is_status(on, TestStatus::Stopped));
    EXPECT_FALSE(on->has_measured());
    EXPECT_FALSE(on.card.file.is_on_card);

    on->start_test();
    on.step_until_it_reads();
    on->stop_test();
    EXPECT_TRUE(is_status(on, TestStatus::Stopped));
    EXPECT_TRUE(on->has_measured());
    EXPECT_TRUE(on->test().written_per_second.has_value());
    EXPECT_FALSE(on->test().read_per_second.has_value());

    on->start_test();                                       /* the numbers of the last one are not those of this one */
    EXPECT_FALSE(on->test().written_per_second.has_value());
    EXPECT_TRUE(on->has_measured());
}

TEST(sd_card_that_is_taken_out_takes_the_test_and_its_results_with_it)
{
    for (const bool is_seen_by_the_look : { true, false }) {
        OnCard on(a_mounted_card());
        on->start_test();
        on->step();
        on->step();
        on.card.is_in = false;
        if (is_seen_by_the_look) on->look();
        else on->step();
        EXPECT_FALSE(on->is_testing());
        EXPECT_TRUE(on->card().slot == SlotState::Empty);
        EXPECT_TRUE(is_status(on, TestStatus::NotRun));
        EXPECT_FALSE(on->has_next_step());
        EXPECT_EQ(on.card.file.removes, 0);                 /* it does not answer any more */
    }
}

TEST(sd_card_results_and_details_are_of_the_card_that_is_in)
{
    OnCard on(a_mounted_card());
    on->start_test();
    on.step_to_the_end();
    EXPECT_TRUE(on->has_measured());
    on->look();
    EXPECT_TRUE(on->has_measured());
    on.card.bytes = 1024;                                   /* changed between two looks, and mounted by the web server */
    on->look();
    EXPECT_FALSE(on->has_measured());
    EXPECT_TRUE(is_status(on, TestStatus::NotRun));
    EXPECT_FALSE(on->details().free_bytes.has_value());
    EXPECT_TRUE(on->has_next_step());
    on->step();
    EXPECT_TRUE(on->details().free_bytes.has_value());
}
#endif
