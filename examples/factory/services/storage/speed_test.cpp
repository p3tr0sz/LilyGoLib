#include "storage.h"

#include "core/time/elapsed_time.h"

#include <cstring>

namespace {

/* At the start of the file: with it the next test knows a file that was left behind, and so does a person. */
constexpr char MARK[] = "Left behind by the SD card speed test of this watch. It can be deleted.\n";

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
    : file_(card.speed_test_file()), clock_(clock), block_(block)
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

SpeedTestState SpeedTest::step()
{
    if (state_ == SpeedTestState::Reading) read_some();
    else if (state_ == SpeedTestState::Writing && has_file_) write_some();
    else if (state_ == SpeedTestState::Writing) make_file();
    return state_;
}

/* The block with the mark is on top of those that are measured. */
void SpeedTest::make_file()
{
    fill(block_);
    memcpy(block_, MARK, sizeof(MARK) - 1);
    const FileStep made = file_.create(block_, BLOCK_BYTES);
    has_file_ = made == FileStep::Ok;
    if (!has_file_) end(made == FileStep::Full ? SpeedTestState::CardFull : SpeedTestState::NoFile);
    fill(block_);
}

void SpeedTest::write_some()
{
    ElapsedTime step;
    step.start(clock_());
    FileStep written;
    do {
        written = file_.write(block_, BLOCK_BYTES);
        if (written == FileStep::Ok) blocks_done_++;
    } while (written == FileStep::Ok && blocks_done_ < BLOCKS && step.elapsed(clock_()) < STEP_MS);
    if (blocks_done_ == BLOCKS) written = file_.end_writing();
    spent_ms_ += step.elapsed(clock_());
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
    ElapsedTime step;
    step.start(clock_());
    bool is_read = blocks_done_ > 0 || file_.start_reading();
    while (is_read && blocks_done_ < BLOCKS) {
        is_read = file_.read(block_, BLOCK_BYTES);
        if (is_read) blocks_done_++;
        if (step.elapsed(clock_()) >= STEP_MS) break;
    }
    spent_ms_ += step.elapsed(clock_());
    if (!is_read) {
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
