#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  speed_test_test.cpp
 * @brief Host tests for the speed test: what is a result, what is none, and that its file is always gone afterwards.
 */
#include "tools/host_test.h"

#include "fake_card_slot.h"
#include "services/storage/shared_card.h"

#include <array>

namespace {

constexpr uint32_t ALL_BYTES = SpeedTest::BLOCKS * SpeedTest::BLOCK_BYTES;

struct Watch {
    Watch()
    {
        fake_card_ms() = 1000;
        slot.mounted_hz = 4000000;
        slot.file.write_ms = 10;
        slot.file.read_ms = 5;
    }

    SpeedTestState run()
    {
        while (test.step() == SpeedTestState::Writing || test.state() == SpeedTestState::Reading) {
        }
        return test.state();
    }

    FakeSlot slot;
    SharedCard card{ slot };
    std::array<uint8_t, SpeedTest::BLOCK_BYTES> block{};
    SpeedTest test{ card, fake_card_clock, block.data() };
};

bool has_a_result(const SpeedTest &test)
{
    return test.written_per_second().has_value() || test.read_per_second().has_value();
}

}   // namespace

TEST(speed_test_measures_both_halves_and_removes_its_file)
{
    Watch watch;
    watch.slot.file.create_ms = 700;                /* making the file is not writing */
    watch.slot.file.end_ms = 360;                   /* what it had not written until then is */
    EXPECT_TRUE(watch.run() == SpeedTestState::Done);
    EXPECT_EQ(watch.slot.file.writes, SpeedTest::BLOCKS);
    EXPECT_EQ(watch.slot.file.reads, SpeedTest::BLOCKS);
    EXPECT_EQ(*watch.test.written_per_second(), ALL_BYTES);         /* 64 * 10 + 360 ms */
    EXPECT_EQ(*watch.test.read_per_second(), ALL_BYTES * 1000u / 320);
    EXPECT_FALSE(watch.slot.file.is_there_now);
    EXPECT_EQ(watch.slot.file.removes, 1u);
    EXPECT_EQ(watch.test.percent(), 100);
}

TEST(speed_test_does_nothing_before_its_first_step_nor_after_its_end)
{
    Watch watch;
    EXPECT_EQ(watch.slot.file.creates, 0u);
    EXPECT_EQ(watch.test.percent(), 0);
    watch.run();
    const uint32_t written = watch.slot.file.writes, read = watch.slot.file.reads;
    EXPECT_TRUE(watch.test.step() == SpeedTestState::Done);
    EXPECT_EQ(watch.slot.file.creates, 1u);
    EXPECT_EQ(watch.slot.file.writes, written);
    EXPECT_EQ(watch.slot.file.reads, read);
}

TEST(speed_test_gives_the_thread_back_after_each_step)
{
    Watch watch;
    int before = 0;
    while (watch.test.state() == SpeedTestState::Writing || watch.test.state() == SpeedTestState::Reading) {
        const uint32_t start_ms = fake_card_ms();
        watch.test.step();
        EXPECT_TRUE(fake_card_ms() - start_ms <= SpeedTest::STEP_MS + watch.slot.file.write_ms);
        EXPECT_TRUE(watch.test.percent() >= before);
        before = watch.test.percent();
    }
    EXPECT_EQ(before, 100);
}

TEST(speed_test_gets_to_its_end_when_each_call_takes_longer_than_a_step)
{
    Watch watch;
    watch.slot.file.write_ms = watch.slot.file.open_ms = watch.slot.file.read_ms = SpeedTest::STEP_MS * 3;
    int steps = 0;
    while (watch.test.state() == SpeedTestState::Writing || watch.test.state() == SpeedTestState::Reading) {
        watch.test.step();
        if (++steps > 1000) break;
    }
    EXPECT_TRUE(watch.test.state() == SpeedTestState::Done);
    EXPECT_EQ(steps, 1 + 2 * static_cast<int>(SpeedTest::BLOCKS));
}

TEST(speed_test_has_no_result_for_what_took_no_time)
{
    Watch watch;
    watch.slot.file.write_ms = 0;
    EXPECT_TRUE(watch.run() == SpeedTestState::Done);
    EXPECT_FALSE(watch.test.written_per_second().has_value());
    EXPECT_TRUE(watch.test.read_per_second().has_value());
}

TEST(speed_test_measures_across_the_wrap_of_the_clock)
{
    Watch watch;
    fake_card_ms() = UINT32_MAX - 100;
    EXPECT_TRUE(watch.run() == SpeedTestState::Done);
    EXPECT_EQ(*watch.test.written_per_second(), ALL_BYTES * 1000u / 640);
}

TEST(speed_test_on_a_full_card_has_no_result_and_leaves_no_file)
{
    for (const uint32_t at : { 1u, 40u, SpeedTest::BLOCKS }) {
        Watch watch;
        watch.slot.file.bad_write = at;
        watch.slot.file.how_bad = FileStep::Full;
        EXPECT_TRUE(watch.run() == SpeedTestState::CardFull);
        EXPECT_FALSE(has_a_result(watch.test));
        EXPECT_FALSE(watch.slot.file.is_there_now);
        EXPECT_EQ(watch.slot.file.writes, at);
        EXPECT_TRUE(watch.test.percent() < 100);
    }
    Watch at_once;
    at_once.slot.file.when_created = FileStep::Full;
    EXPECT_TRUE(at_once.run() == SpeedTestState::CardFull);
}

TEST(speed_test_says_which_half_failed)
{
    Watch no_file;
    no_file.slot.file.when_created = FileStep::Failed;
    EXPECT_TRUE(no_file.run() == SpeedTestState::NoFile);
    EXPECT_EQ(no_file.slot.file.writes, 0u);

    Watch writing;
    writing.slot.file.bad_write = 3;
    EXPECT_TRUE(writing.run() == SpeedTestState::WriteFailed);
    EXPECT_FALSE(has_a_result(writing.test));
    EXPECT_FALSE(writing.slot.file.is_there_now);

    Watch closing;
    closing.slot.file.when_ended = FileStep::Failed;
    EXPECT_TRUE(closing.run() == SpeedTestState::WriteFailed);
    EXPECT_FALSE(has_a_result(closing.test));

    Watch opening;
    opening.slot.file.can_open = false;
    EXPECT_TRUE(opening.run() == SpeedTestState::ReadFailed);
    EXPECT_EQ(opening.slot.file.reads, 0u);

    Watch reading;
    reading.slot.file.bad_read = SpeedTest::BLOCKS;
    EXPECT_TRUE(reading.run() == SpeedTestState::ReadFailed);
    EXPECT_TRUE(reading.test.written_per_second().has_value());     /* that half was measured */
    EXPECT_FALSE(reading.test.read_per_second().has_value());
    EXPECT_FALSE(reading.slot.file.is_there_now);
}

TEST(speed_test_removes_its_file_wherever_it_is_left)
{
    for (int steps = 0; steps < 60; steps++) {
        FakeSlot slot;
        slot.mounted_hz = 4000000;
        slot.file.write_ms = slot.file.read_ms = 20;
        SharedCard card(slot);
        std::array<uint8_t, SpeedTest::BLOCK_BYTES> block;
        {
            SpeedTest test(card, fake_card_clock, block.data());
            for (int i = 0; i < steps; i++) test.step();
        }
        EXPECT_FALSE(slot.file.is_there_now);
        EXPECT_EQ(slot.file.removes, slot.file.creates);
    }
}

/* The card is unmounted from the web while the page tests it: that removes the file first. */
TEST(speed_test_ends_when_the_card_is_unmounted_during_it)
{
    Watch watch;
    watch.test.step();
    watch.test.step();
    watch.card.unmount();
    EXPECT_FALSE(watch.slot.file.is_there_now);
    watch.slot.file.bad_write = watch.slot.file.writes + 1;         /* there is no file to write to */
    EXPECT_TRUE(watch.run() == SpeedTestState::WriteFailed);
    EXPECT_EQ(watch.slot.file.removes, 1u);
}

TEST(speed_test_marks_its_file_as_what_it_is)
{
    Watch watch;
    watch.test.step();
    EXPECT_EQ(watch.slot.file.first_block.size(), SpeedTest::BLOCK_BYTES);
    EXPECT_EQ(watch.slot.file.first_block.find("Left behind by the SD card speed test"), 0u);
}
#endif
