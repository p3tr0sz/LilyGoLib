#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  speed_test_test.cpp
 * @brief Host tests for the speed test: what is a result, what is none, and that its file is always gone afterwards.
 */
#include "tools/host_test.h"

#include "fake_card_slot.h"
#include "real_folder.h"
#include "services/storage/card_test_file.h"
#include "services/storage/shared_card.h"

#include <array>

#include <fcntl.h>

namespace {

constexpr uint32_t ALL_BYTES = SpeedTest::BLOCKS * SpeedTest::BLOCK_BYTES;

constexpr uint32_t WRITE_MS = 10, READ_MS = 5;

constexpr uint32_t steps_for(uint32_t block_ms)
{
    const uint32_t blocks = (SpeedTest::STEP_MS + block_ms - 1) / block_ms;         /* in one step */
    return (SpeedTest::BLOCKS + blocks - 1) / blocks;
}
constexpr uint32_t STEPS_TO_WRITE = steps_for(WRITE_MS), STEPS_TO_READ = steps_for(READ_MS);
static_assert(STEPS_TO_WRITE == 22 && STEPS_TO_READ == 11, "3 and 6 blocks in a step");

struct Watch {
    Watch()
    {
        fake_card_ms() = 1000;
        slot.mounted_hz = 4000000;
        slot.file.write_ms = WRITE_MS;
        slot.file.read_ms = READ_MS;
    }

    SpeedTestState run()
    {
        while (test.step() == SpeedTestState::Writing || test.state() == SpeedTestState::Reading) {
        }
        return test.state();
    }

    FakeSlot slot;
    SharedCard card{ slot, fake_card_clock };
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
    watch.slot.file.create_ms = 700;                /* only writing and reading is measured */
    watch.slot.file.open_ms = 7;
    watch.slot.file.close_ms = 9;
    EXPECT_TRUE(watch.run() == SpeedTestState::Done);
    EXPECT_EQ(watch.slot.file.writes, SpeedTest::BLOCKS);
    EXPECT_EQ(watch.slot.file.reads, SpeedTest::BLOCKS);
    EXPECT_EQ(*watch.test.written_per_second(), ALL_BYTES * 1000u / 640);
    EXPECT_EQ(*watch.test.read_per_second(), ALL_BYTES * 1000u / 320);
    EXPECT_FALSE(watch.slot.file.is_there_now);
    EXPECT_EQ(watch.slot.file.removes, 1u);
    EXPECT_EQ(watch.test.percent(), 100);
}

/* Opening looks through the root of the card, which can have a thousand files. */
TEST(speed_test_opens_its_file_once_in_a_step_however_long_that_takes)
{
    for (const uint32_t open_ms : { 0u, SpeedTest::STEP_MS * 5 }) {
        Watch watch;
        watch.slot.file.open_ms = open_ms;
        uint32_t steps = 1;
        while (watch.test.step() != SpeedTestState::Done && steps < 1000) steps++;
        EXPECT_EQ(steps, 1 + STEPS_TO_WRITE + STEPS_TO_READ);
        EXPECT_EQ(watch.slot.file.opens, STEPS_TO_WRITE + STEPS_TO_READ);
        EXPECT_EQ(watch.slot.file.closes, watch.slot.file.opens);
    }
}

TEST(speed_test_reads_each_block_once_but_not_the_one_with_the_mark)
{
    Watch watch;
    watch.run();
    const uint32_t blocks = SpeedTest::STEP_MS / READ_MS;
    EXPECT_EQ(watch.slot.file.read_from.size(), size_t{ STEPS_TO_READ });
    for (uint32_t step = 0; step < watch.slot.file.read_from.size(); step++) {
        EXPECT_EQ(watch.slot.file.read_from[step], (1 + step * blocks) * SpeedTest::BLOCK_BYTES);
    }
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
    closing.slot.file.bad_close = STEPS_TO_WRITE;
    EXPECT_TRUE(closing.run() == SpeedTestState::WriteFailed);
    EXPECT_FALSE(has_a_result(closing.test));

    Watch opening;
    opening.slot.file.bad_open = STEPS_TO_WRITE + 1;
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
        SharedCard card(slot, fake_card_clock);
        std::array<uint8_t, SpeedTest::BLOCK_BYTES> block;
        {
            SpeedTest test(card, fake_card_clock, block.data());
            for (int i = 0; i < steps; i++) test.step();
        }
        EXPECT_FALSE(slot.file.is_there_now);
        EXPECT_EQ(slot.file.removes, slot.file.creates);
    }
}

/* From the web, while the page tests it: that removes the file first. */
TEST(speed_test_ends_when_the_card_is_unmounted_during_it_also_when_it_is_mounted_again)
{
    for (const bool is_mounted_again : { false, true }) {
        Watch watch;
        watch.test.step();
        watch.test.step();
        const uint32_t written = watch.slot.file.writes;
        watch.card.unmount();
        EXPECT_FALSE(watch.slot.file.is_there_now);
        if (is_mounted_again) mount_card(watch.card);
        EXPECT_TRUE(watch.run() == SpeedTestState::WriteFailed);
        EXPECT_FALSE(has_a_result(watch.test));
        EXPECT_EQ(watch.slot.file.writes, written);
        EXPECT_EQ(watch.slot.file.creates, 1u);
        EXPECT_EQ(watch.slot.file.removes, 1u);
    }
}

TEST(speed_test_ends_when_the_card_is_taken_out_and_asks_it_nothing_more)
{
    Watch watch;
    watch.test.step();
    watch.test.step();
    const uint32_t opened = watch.slot.file.opens;
    watch.slot.is_in = false;
    EXPECT_TRUE(watch.test.step() == SpeedTestState::Writing);          /* or was it only the pin? */
    fake_card_ms() += 1000;
    EXPECT_TRUE(watch.test.step() == SpeedTestState::WriteFailed);
    EXPECT_EQ(watch.slot.file.opens, opened);
    EXPECT_EQ(watch.slot.file.removes, 0u);
    EXPECT_EQ(watch.slot.file.forgotten, 1u);

    Watch empty;
    empty.slot.is_in = false;
    empty.test.step();
    fake_card_ms() += 1000;
    EXPECT_TRUE(empty.test.step() == SpeedTestState::NoFile);
    EXPECT_EQ(empty.slot.file.creates, 0u);
}

TEST(speed_test_waits_a_step_when_the_pin_could_not_be_read)
{
    Watch watch;
    for (int i = 0; i < 1000 && watch.test.percent() < 100; i++) {
        const uint32_t opened = watch.slot.file.opens;
        watch.slot.failed_reads = 1;
        watch.test.step();
        EXPECT_EQ(watch.slot.file.opens, opened);
        watch.test.step();
    }
    EXPECT_TRUE(watch.test.state() == SpeedTestState::Done);
}

TEST(speed_test_has_no_file_open_between_two_steps)
{
    Watch watch;
    while (watch.test.state() == SpeedTestState::Writing || watch.test.state() == SpeedTestState::Reading) {
        watch.test.step();
        EXPECT_FALSE(watch.slot.file.is_open);
    }
}

TEST(speed_test_has_a_number_of_its_own_in_each_file)
{
    Watch first;
    first.test.step();
    const uint32_t number = first.slot.file.test_of_file;
    Watch second;
    fake_card_ms() += 5000;
    second.test.step();
    EXPECT_TRUE(second.slot.file.test_of_file != number);
}

namespace {

/* On a real folder, so that file numbers are real ones. */
struct WatchWithFolder {
    WatchWithFolder()
    {
        fake_card_ms() = 1000;
        slot.mounted_hz = 4000000;
        folder.put("music.wav", "eleven byte");
        folder.put(NAME, "a file of a person");
        next_number = next_file_number();
    }

    int open_music() const { return open(folder.path_of("music.wav").c_str(), O_RDWR); }
    bool has_only_what_was_there() const
    {
        return folder.names().size() == 2 && folder.text_of("music.wav") == "eleven byte" &&
               folder.text_of(NAME) == "a file of a person";
    }
    static constexpr const char *NAME = "lilygo-speed-test-1.tmp", *NEXT_NAME = "lilygo-speed-test-2.tmp";

    RealFolder folder;
    CardTestFile file{ folder.path.c_str() };
    FakeSlot slot{ &file };
    SharedCard card{ slot, fake_card_clock };
    std::array<uint8_t, SpeedTest::BLOCK_BYTES> block{};
    int next_number = 0;
};

SpeedTestState run_to_its_end(SpeedTest &test)
{
    while (test.step() == SpeedTestState::Writing || test.state() == SpeedTestState::Reading) {
    }
    return test.state();
}

}   // namespace

/* Music from the desktop mounts the card past the service: no file number is good any more, and its file gets the one that
 * the test had. */
TEST(speed_test_writes_into_no_other_file_when_the_card_is_mounted_past_the_service)
{
    WatchWithFolder watch;
    SpeedTest test(watch.card, fake_card_clock, watch.block.data());
    test.step();
    EXPECT_EQ(watch.folder.names().size(), 3u);
    watch.slot.mounted_hz = 20000000;
    close(watch.next_number);
    const int music = watch.open_music();
    EXPECT_EQ(music, watch.next_number);
    EXPECT_TRUE(run_to_its_end(test) == SpeedTestState::Done);      /* its file is still its own */
    close(music);
    EXPECT_TRUE(watch.has_only_what_was_there());
}

TEST(speed_test_ends_when_another_card_has_a_file_of_the_same_name)
{
    WatchWithFolder watch;
    SpeedTest test(watch.card, fake_card_clock, watch.block.data());
    test.step();
    EXPECT_EQ(watch.folder.text_of(watch.NEXT_NAME).size(), SpeedTest::BLOCK_BYTES);
    const std::string of_a_person(SpeedTest::BLOCK_BYTES, 'x');
    watch.folder.put(watch.NEXT_NAME, of_a_person);
    EXPECT_TRUE(test.step() == SpeedTestState::WriteFailed);
    EXPECT_TRUE(watch.folder.text_of(watch.NEXT_NAME) == of_a_person);
}

/* fake_card_clock() stands still here, so a step does a whole half: this one goes on by itself. */
static uint32_t ticking_clock()
{
    return fake_card_ms() += 7;
}

TEST(speed_test_on_a_real_folder_leaves_no_file_there_and_none_open)
{
    WatchWithFolder watch;
    const FewFiles as_on_the_watch(5);
    for (int time = 0; time < 12; time++) {
        SpeedTest test(watch.card, ticking_clock, watch.block.data());
        EXPECT_TRUE(run_to_its_end(test) == SpeedTestState::Done);
        EXPECT_TRUE(test.written_per_second().has_value() && test.read_per_second().has_value());
    }
    for (int steps = 0; steps < 60; steps++) {
        {
            SpeedTest test(watch.card, ticking_clock, watch.block.data());
            for (int i = 0; i < steps; i++) test.step();
        }
        EXPECT_TRUE(watch.has_only_what_was_there());
        EXPECT_EQ(next_file_number(), watch.next_number);
    }
}

TEST(speed_test_on_a_card_that_gets_full_says_so_and_removes_what_it_wrote)
{
    for (const uint32_t room : { 1000u, 5000u, 100000u, ALL_BYTES + 4095 }) {      /* never whole blocks: see SmallFiles */
        WatchWithFolder watch;
        SpeedTest test(watch.card, ticking_clock, watch.block.data());
        const SmallFiles full(room);
        EXPECT_TRUE(run_to_its_end(test) == SpeedTestState::CardFull);
        EXPECT_FALSE(has_a_result(test));
        EXPECT_TRUE(watch.has_only_what_was_there());
    }
}
#endif
