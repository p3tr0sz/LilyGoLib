#include "storage.h"

#include "core/time/elapsed_time.h"

namespace {

void fill(uint8_t *block)
{
    for (size_t i = 0; i < SpeedTest::BLOCK_BYTES; i++) block[i] = static_cast<uint8_t>(i);
}

std::optional<uint32_t> per_second(uint32_t ms)
{
    if (ms == 0) return std::nullopt;
    return static_cast<uint32_t>(uint64_t{ SpeedTest::BLOCKS } * SpeedTest::BLOCK_BYTES * 1000 / ms);
}

}   // namespace

SpeedTest::SpeedTest(CardStorage &card, Clock clock, uint8_t *block)
    : card_(card), file_(card.speed_test_file()), clock_(clock), block_(block)
{
}

SpeedTest::~SpeedTest()
{
    if (has_file_) file_.remove();
}

void SpeedTest::end(SpeedTestState state)
{
    if (has_file_) file_.remove();
    has_file_ = false;
    state_ = state;
}

/* A card that was taken out is seen before it is asked for anything, as it would take its time not to answer. */
SpeedTestState SpeedTest::step()
{
    if (state_ != SpeedTestState::Writing && state_ != SpeedTestState::Reading) return state_;
    if (!card_.look().is_mounted) lose_card();
    else if (card_.may_be_gone()) return state_;                    /* one of the next steps knows */
    else if (state_ == SpeedTestState::Reading) read_some();
    else if (has_file_) write_some();
    else make_file();
    return state_;
}

void SpeedTest::lose_card()
{
    if (state_ == SpeedTestState::Reading) end(SpeedTestState::ReadFailed);
    else end(has_file_ ? SpeedTestState::WriteFailed : SpeedTestState::NoFile);
}

/* The first block, with the mark, is on top of those that are measured. */
void SpeedTest::make_file()
{
    fill(block_);
    const FileStep made = file_.create(block_, BLOCK_BYTES, clock_());
    has_file_ = made == FileStep::Ok;
    if (!has_file_) end(made == FileStep::Full ? SpeedTestState::CardFull : SpeedTestState::NoFile);
    fill(block_);
}

/* As many blocks as a step has time for, one at least. The file is open for all of them: opening it looks through the names
 * in the root of the card, which takes too long to do it for each. */
FileStep SpeedTest::write_blocks()
{
    ElapsedTime writing;
    writing.start(clock_());
    uint32_t took_ms = 0;
    FileStep written = FileStep::Ok;
    while (written == FileStep::Ok && blocks_done_ < BLOCKS && took_ms < STEP_MS) {
        written = file_.write(block_, BLOCK_BYTES);
        if (written == FileStep::Ok) blocks_done_++;
        took_ms = writing.elapsed(clock_());
    }
    spent_ms_ += took_ms;
    const bool is_closed = file_.close();
    return is_closed || written != FileStep::Ok ? written : FileStep::Failed;
}

bool SpeedTest::read_blocks()
{
    ElapsedTime reading;
    reading.start(clock_());
    uint32_t took_ms = 0;
    bool is_read = true;
    while (is_read && blocks_done_ < BLOCKS && took_ms < STEP_MS) {
        is_read = file_.read(block_, BLOCK_BYTES);
        if (is_read) blocks_done_++;
        took_ms = reading.elapsed(clock_());
    }
    spent_ms_ += took_ms;
    file_.close();
    return is_read;
}

void SpeedTest::write_some()
{
    const bool is_open = file_.open_to_write();
    const FileStep written = is_open ? write_blocks() : FileStep::Failed;
    if (written != FileStep::Ok) {
        end(written == FileStep::Full ? SpeedTestState::CardFull : SpeedTestState::WriteFailed);
    } else if (blocks_done_ == BLOCKS) {
        written_per_second_ = per_second(spent_ms_);
        blocks_done_ = 0;
        spent_ms_ = 0;
        state_ = SpeedTestState::Reading;
    }
}

void SpeedTest::read_some()
{
    const bool is_open = file_.open_to_read((1 + blocks_done_) * BLOCK_BYTES);
    if (!is_open || !read_blocks()) {
        end(SpeedTestState::ReadFailed);
    } else if (blocks_done_ == BLOCKS) {
        read_per_second_ = per_second(spent_ms_);
        end(SpeedTestState::Done);
    }
}

int SpeedTest::percent() const
{
    if (state_ == SpeedTestState::Done) return 100;
    const uint32_t before = state_ == SpeedTestState::Reading || state_ == SpeedTestState::ReadFailed ? BLOCKS : 0;
    return static_cast<int>((before + blocks_done_) * 100 / (2 * BLOCKS));
}
